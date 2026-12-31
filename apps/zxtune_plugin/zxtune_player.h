#ifndef __ZXTUNE_PLAYER_H__
#define __ZXTUNE_PLAYER_H__

#include "zxtune_options.h"

#include <tools/cycle_buffer.h>
#include <make_ptr.h>
#include <parameters/container.h>
#include <core/service.h>
#include <module/holder.h>
#include <module/players/pipeline.h>
#include <sound/receiver.h>
#include <cstring>

#pragma once

namespace ZXTune
{

class BufferRender : public Sound::Receiver
{
public:
	typedef std::shared_ptr<BufferRender> Ptr;

	BufferRender()
		: Buffer(32768)
		, DoneSamples()
	{
	}

	void ApplyData(Sound::Chunk data) override
	{
		Buffer.Put(data.begin(), data.size());
	}

	void Flush() override
	{
	}

	std::size_t GetCurrentSample() const
	{
		return DoneSamples;
	}

	std::size_t GetSamples(std::size_t count, Sound::Sample* target)
	{
		const Sound::Sample* part1 = 0;
		std::size_t part1Size = 0;
		const Sound::Sample* part2 = 0;
		std::size_t part2Size = 0;
		if(const std::size_t toGet = Buffer.Peek(count, part1, part1Size, part2, part2Size))
		{
			std::memcpy(target, part1, part1Size * sizeof(*part1));
			if(part2)
			{
				std::memcpy(target + part1Size, part2, part2Size * sizeof(*part2));
			}
			Buffer.Consume(toGet);
			DoneSamples += toGet;
			return toGet;
		}
		return 0;
	}

	void Reset()
	{
		Buffer.Reset();
		DoneSamples = 0;
	}
private:
	CycleBuffer<Sound::Sample> Buffer;
	std::size_t DoneSamples;
};

class PlayerWrapper
{
public:
	typedef std::shared_ptr<PlayerWrapper> Ptr;

	PlayerWrapper(Parameters::Container::Ptr params, Parameters::Accessor::Ptr properties, Module::Renderer::Ptr renderer, BufferRender::Ptr buffer)
		: Params(params)
		, Properties(properties)
		, Renderer(renderer)
		, Buffer(buffer)
		, StereoSeparation(GetStereoSeparation())
	{
	}

	std::size_t RenderSound(Sound::Sample* target, std::size_t samples)
	{
		std::size_t result = 0;
		while(samples)
		{
			const std::size_t got = Buffer->GetSamples(samples, target);
			target += got;
			samples -= got;
			result += got;
			if(!samples)
				break;
			auto chunk = Renderer->Render();
            if(chunk.empty())
				break;
			MixStereo(chunk);
            Buffer->ApplyData(std::move(chunk));
		}
		return result;
	}

	void Seek(double p_seconds)
	{
		Renderer->SetPosition(Time::AtMillisecond(p_seconds*1000.0));
		Buffer->Reset(); //drop the rest of the frame rendered before seeking
	}

	void Reset()
	{
		Renderer->Reset();
		Buffer->Reset();
	}

	// Changes sound options while playing. Should not be called simultaneously with rendering.
	// Fading and silence detection are set up once when the player is created.
	void ApplyOptions()
	{
		CopyOptions(*Properties, *Params);
		StereoSeparation = GetStereoSeparation();
	}

	Parameters::Container::Ptr GetParameters() const
	{
		return Params;
	}

	static Ptr Create(const Module::Holder& holder)
	{
		const Parameters::Container::Ptr params = Parameters::Container::Create();
		const Parameters::Accessor::Ptr properties = holder.GetModuleProperties();
		CopyOptions(*properties, *params);
		properties->Process(*params); //copy initial properties
		const BufferRender::Ptr buffer = MakePtr<BufferRender>();
		const Module::Renderer::Ptr renderer = Module::CreatePipelinedRenderer(holder, params);
		return MakePtr<PlayerWrapper>(params, properties, renderer, buffer);
	}
private:
	// Properties of the module have priority over options. They are not touched, so version of parameters isn't changed without need
	class OptionsFilter : public Parameters::Visitor
	{
	public:
		OptionsFilter(const Parameters::Accessor& properties, Parameters::Visitor& delegate)
			: Properties(properties)
			, Delegate(delegate)
		{
		}
		void SetValue(Parameters::Identifier name, Parameters::IntType val) override
		{
			if(!Properties.FindInteger(name))
				Delegate.SetValue(name, val);
		}
		void SetValue(Parameters::Identifier name, StringView val) override
		{
			if(!Properties.FindString(name))
				Delegate.SetValue(name, val);
		}
		void SetValue(Parameters::Identifier name, Binary::View val) override
		{
			if(!Properties.FindData(name))
				Delegate.SetValue(name, val);
		}
	private:
		const Parameters::Accessor& Properties;
		Parameters::Visitor& Delegate;
	};

	static void CopyOptions(const Parameters::Accessor& properties, Parameters::Container& params)
	{
		OptionsFilter filter(properties, params);
		GetPlaybackOptions(filter);
	}

	// Moves channels to the center. The result is always between the source values, so it can't be clipped
	void MixStereo(Sound::Chunk& chunk) const
	{
		if(StereoSeparation >= 100)
			return;
		const int own = 100 + StereoSeparation;
		const int other = 100 - StereoSeparation;
		for(auto& s : chunk)
		{
			const int left = s.Left();
			const int right = s.Right();
			s = Sound::Sample((left*own + right*other)/200, (right*own + left*other)/200);
		}
	}

	const Parameters::Container::Ptr Params;
	const Parameters::Accessor::Ptr Properties;
	const Module::Renderer::Ptr Renderer;
	const BufferRender::Ptr Buffer;
	int StereoSeparation;
};

static const auto& GetService()
{
	static const auto service = ZXTune::Service::Create(CreateOptionsAccessor());
	return *service;
}

}
//namespace ZXTune

#endif//__ZXTUNE_PLAYER_H__
