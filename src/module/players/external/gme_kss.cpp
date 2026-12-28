/**
 *
 * @file
 *
 * @brief  KSS tracks search implementation
 *
 **/

#include "module/players/external/gme_kss.h"

#include "tools/xrange.h"

#include "3rdparty/gme/gme/Kss_Core.h"

#include <array>
#include <memory>
#include <set>

namespace Module::GME
{
  // Executes player code without sound synthesis, only values written to sound chips are analyzed
  class KssProbe : public Kss_Core
  {
  public:
    explicit KssProbe(Binary::View data)
    {
      Loaded = !load_mem(data.Start(), static_cast<long>(data.Size()));
      if (Loaded)
      {
        const auto flags = header().device_flags;
        IsSMS = 0 != (flags & 0x02);
        FramesPerSecond = 0 != (flags & 0x40) ? 50 : 60;
        FrameDuration = CLOCK_RATE / FramesPerSecond;
        SccMask = 0 != (flags & (IsSMS ? 0x02 : 0x84)) ? 0 : 0xc000;
        set_play_period(FrameDuration);
      }
    }

    //! @return Fingerprint of chips registers changes or 0 if track is silent
    uint64_t Analyze(uint_t track)
    {
      if (!Loaded)
      {
        return 0;
      }
      Chips = {};
      Audible = false;
      Hash = 14695981039346656037ull;
      if (start_track(static_cast<int>(track)))
      {
        return 0;
      }
      // player is called at the very end of the frame if initialization is finished
      const uint_t playAddress = header().play_addr[0] | (header().play_addr[1] << 8);
      bool isStarted = false;
      for (Frame = 0; Frame < DURATION * FramesPerSecond; ++Frame)
      {
        if (end_frame(FrameDuration))
        {
          break;
        }
        isStarted |= cpu.r.pc == playAddress;
        if (!isStarted && Frame > HANG_DURATION * FramesPerSecond)
        {
          break;
        }
      }
      return isStarted && Audible ? Hash : 0;
    }

  private:
    void cpu_write(addr_t addr, int data) override
    {
      *cpu.write(addr) = data;
      if ((addr & SccMask) != 0x8000)
      {
        return;
      }
      if (addr == 0x9000)
      {
        set_bank(0, data & 0xff);
      }
      else if (addr == 0xb000)
      {
        set_bank(1, data & 0xff);
      }
      else if (const uint_t reg = (addr & 0xdfff) - 0x9800; reg < Chips.Scc.size())
      {
        if (Set(Chips.Scc, SCC, reg, data) && reg >= 0x80)
        {
          for (const auto chan : xrange(5))
          {
            Audible |= 0 != (Chips.Scc[0x8a + chan] & 15) && 0 != (Chips.Scc[0x8f] & (1 << chan));
          }
        }
      }
    }

    int cpu_in(time_t time, addr_t addr) override
    {
      switch (addr & 0xff)
      {
      case 0xa2:
        return Chips.Psg[Chips.PsgReg & 15];
      case 0xc0:
      case 0xc1:
        return 0x06;
      default:
        return Kss_Core::cpu_in(time, addr);
      }
    }

    void cpu_out(time_t /*time*/, addr_t addr, int value) override
    {
      const auto data = static_cast<uint8_t>(value);
      switch (addr & 0xff)
      {
      case 0xa0:
        Chips.PsgReg = data;
        break;
      case 0xa1:
        WritePsg(data);
        break;
      case 0x7e:
      case 0x7f:
        WriteSmsPsg(data);
        break;
      case 0x7c:
      case 0xf0:
        Chips.OpllReg = data;
        break;
      case 0x7d:
      case 0xf1:
        WriteOpll(data);
        break;
      case 0xc0:
        Chips.OplReg = data;
        break;
      case 0xc1:
        WriteOpl(data);
        break;
      case 0xfe:
        set_bank(0, data);
        break;
      }
    }

    void update_gain() override {}

    void WritePsg(uint8_t data)
    {
      if (Chips.PsgReg < Chips.Psg.size() && Set(Chips.Psg, PSG, Chips.PsgReg, data))
      {
        const auto mixer = Chips.Psg[7];
        for (const auto chan : xrange(3))
        {
          const bool isEnabled = 0x09 != ((mixer >> chan) & 0x09);
          Audible |= !IsSMS && isEnabled && 0 != (Chips.Psg[8 + chan] & 0x1f);
        }
      }
    }

    void WriteSmsPsg(uint8_t data)
    {
      if (!IsSMS)
      {
        return;
      }
      // 1ccvdddd for the first byte, 0-dddddd for the second one
      if (0 != (data & 0x80))
      {
        Chips.SmsReg = (data >> 4) & 7;
      }
      const uint_t reg = Chips.SmsReg * 2 + (0 != (data & 0x80) ? 0 : 1);
      if (Set(Chips.Sms, SMS, reg, data) && 0 != (Chips.SmsReg & 1))
      {
        Audible |= 0x0f != (data & 0x0f);
      }
    }

    void WriteOpll(uint8_t data)
    {
      const auto reg = Chips.OpllReg;
      if (0 != (header().device_flags & 0x01) && reg < Chips.Opll.size() && Set(Chips.Opll, OPLL, reg, data))
      {
        Audible |= (reg >= 0x20 && reg <= 0x28 && 0 != (data & 0x10))
                   || (reg == 0x0e && 0 != (data & 0x20) && 0 != (data & 0x1f));
      }
    }

    void WriteOpl(uint8_t data)
    {
      const auto reg = Chips.OplReg;
      if (!IsSMS && 0 != (header().device_flags & 0x08) && Set(Chips.Opl, OPL, reg, data))
      {
        Audible |= (reg >= 0xb0 && reg <= 0xb8 && 0 != (data & 0x20))
                   || (reg == 0xbd && 0 != (data & 0x20) && 0 != (data & 0x1f)) || (reg == 0x07 && 0 != (data & 0x80));
      }
    }

    enum ChipType
    {
      PSG,
      SMS,
      SCC,
      OPLL,
      OPL
    };

    template<class T>
    bool Set(T& regs, ChipType chip, uint_t reg, int value)
    {
      const auto data = static_cast<uint8_t>(value);
      if (regs[reg] == data)
      {
        return false;
      }
      regs[reg] = data;
      for (const uint_t val : {Frame, uint_t(chip), reg, uint_t(data)})
      {
        Hash = (Hash ^ val) * 1099511628211ull;
      }
      return true;
    }

  private:
    static const int CLOCK_RATE = 3579545;
    // in seconds
    static const uint_t DURATION = 12;
    static const uint_t HANG_DURATION = 2;

    struct ChipsState
    {
      uint8_t PsgReg = 0;
      uint8_t SmsReg = 0;
      uint8_t OpllReg = 0;
      uint8_t OplReg = 0;
      std::array<uint8_t, 16> Psg = {};
      std::array<uint8_t, 16> Sms = {};
      std::array<uint8_t, 0x90> Scc = {};
      std::array<uint8_t, 0x40> Opll = {};
      std::array<uint8_t, 0x100> Opl = {};
    };

    bool Loaded = false;
    bool IsSMS = false;
    uint_t FramesPerSecond = 0;
    int FrameDuration = 0;
    int SccMask = 0;
    ChipsState Chips;
    uint_t Frame = 0;
    bool Audible = false;
    uint64_t Hash = 0;
  };

  std::vector<bool> FindKssTracks(Binary::View data)
  {
    std::vector<bool> result(MAX_KSS_TRACKS);
    const auto probe = std::make_unique<KssProbe>(data);
    std::set<uint64_t> known;
    for (const auto track : xrange(MAX_KSS_TRACKS))
    {
      const auto hash = probe->Analyze(track);
      result[track] = hash != 0 && known.insert(hash).second;
    }
    return result;
  }
}  // namespace Module::GME
