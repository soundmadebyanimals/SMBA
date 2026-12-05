#include "plugin.hpp"
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

struct Tremoloon : Module {
  std::vector<float> ir;     // mono IR samples
  int irLen = 0;
  int irPos = 0;             // write head for circular FIR (input history)
  float phase = 0.f;

  std::vector<float> xhist;  // circular input history, same length as IR
  bool irLoaded = false;

	enum ParamId {
		RATE_PARAM,
		DEPTH_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		RATE_INPUT,
		DEPTH_INPUT,
		SIGNAL_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		EFFECT_OUTPUT,
		LFO_OUTPUT,
		CONV_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		BLINK_LIGHT,
		LIGHTS_LEN
	};

	Tremoloon() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		//configParam(RATE_PARAM, 0.f, 1.f, 0.f, "");
		configParam(RATE_PARAM, -8.f, 10.f, 1.f, "Rate", " Hz", 2, 1);
		configParam(DEPTH_PARAM, 0.f, 1.f, 0.f, "");
		configInput(RATE_INPUT, "");
		configInput(DEPTH_INPUT, "");
		configInput(SIGNAL_INPUT, "");
		configOutput(EFFECT_OUTPUT, "");
		configOutput(LFO_OUTPUT, "");
		configOutput(CONV_OUTPUT, "");
	}

	void onAdd(const AddEvent& e) override {
    Module::onAdd(e);

    // Locate file in res/
    std::string path = asset::plugin(pluginInstance, "res/loon02.wav");

    drwav wav;
    if (!drwav_init_file(&wav, path.c_str(), nullptr)) {
        WARN("Failed to open WAV: %s", path.c_str());
        irLoaded = false;
        return;
    }

    // Read whole file as float32 interleaved
    uint64_t totalFrames = wav.totalPCMFrameCount;
    std::vector<float> interleaved(totalFrames * wav.channels);
    uint64_t framesRead = drwav_read_pcm_frames_f32(&wav, totalFrames, interleaved.data());
    drwav_uninit(&wav);

    if (framesRead == 0) {
        WARN("WAV read returned 0 frames: %s", path.c_str());
        irLoaded = false;
        return;
    }

    // Convert to mono (average channels)
    irLen = (int)framesRead;
    ir.assign(irLen, 0.f);

    for (int i = 0; i < irLen; ++i) {
        float s = 0.f;
        for (uint32_t ch = 0; ch < wav.channels; ++ch) {
            s += interleaved[i * wav.channels + ch];
        }
        ir[i] = s / (float)wav.channels;
    }

    // Optional: normalize IR to prevent huge gain
    float maxAbs = 0.f;
    for (float v : ir) maxAbs = std::max(maxAbs, std::abs(v));
    if (maxAbs > 1e-9f) {
        float g = 1.f / maxAbs;
        for (float& v : ir) v *= g;
    }

    // Init circular history
    xhist.assign(irLen, 0.f);
    irPos = 0;
    irLoaded = true;

    INFO("Loaded IR: %s, frames=%d", path.c_str(), irLen);
  }

  void process(const ProcessArgs& args) override {
    // define our variables
	int channels = std::max({1, inputs[SIGNAL_INPUT].getChannels(), inputs[DEPTH_INPUT].getChannels()});
    float rate = params[RATE_PARAM].getValue();
    float depthParam = params[DEPTH_PARAM].getValue();
    rate += inputs[RATE_INPUT].getVoltage();

	float freq = 2 * std::exp2(rate);
	phase += freq * args.sampleTime;
	phase -= std::floor(phase);
	float modulation = std::sin(2.f * float(M_PI) * phase);

	for (int c = 0; c < channels; c++) {
		// 1) Get inputs
		float signalIn = inputs[SIGNAL_INPUT].getPolyVoltage(c);
		// 2) 
		float signalOut = signalIn * modulation * depthParam; 

		// Set output
		outputs[EFFECT_OUTPUT].setVoltage(signalOut, c);
	}

	rate += inputs[RATE_INPUT].getVoltage();
	lights[BLINK_LIGHT].setBrightness(rate);
  }
};


struct TremoloonWidget : ModuleWidget {
	TremoloonWidget(Tremoloon* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Tremoloon.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(15.237, 13.709)), module, Tremoloon::RATE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(27.237, 13.709)), module, Tremoloon::DEPTH_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(15.362, 23.834)), module, Tremoloon::RATE_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(27.362, 23.834)), module, Tremoloon::DEPTH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(24.719, 37.614)), module, Tremoloon::SIGNAL_INPUT));

		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(7.971, 110.0)), module, Tremoloon::EFFECT_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(17.972, 110.0)), module, Tremoloon::LFO_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(27.972, 110.0)), module, Tremoloon::CONV_OUTPUT));

		addChild(createLightCentered<MediumLight<RedLight>>(mm2px(Vec(8.386, 59.352)), module, Tremoloon::BLINK_LIGHT));
	}
};


Model* modelTremoloon = createModel<Tremoloon, TremoloonWidget>("Tremoloon");
