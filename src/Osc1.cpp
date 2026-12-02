#include "plugin.hpp"

float phase = 0.f;
float blinkPhase = 0.f;

struct Osc1 : Module {
	enum ParamId {
		FREQ_PARAM,
		PW_PARAM,
		FMCV_PARAM,
		LFM_PARAM,
		SOFT_PARAM,
		PWMCV_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		FM_INPUT,
		PITCH_INPUT,
		SYNC_INPUT,
		PWM_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		SIN_OUTPUT,
		SQR_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		FREQ_LIGHT,
		LIGHTS_LEN
	};

	Osc1() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(FREQ_PARAM, 0.f, 1.f, 0.f, "");
		configParam(PW_PARAM, 0.f, 1.f, 0.f, "");
		configParam(FMCV_PARAM, 0.f, 1.f, 0.f, "");
		configParam(LFM_PARAM, 0.f, 1.f, 0.f, "");
		configParam(SOFT_PARAM, 0.f, 1.f, 0.f, "");
		configParam(PWMCV_PARAM, 0.f, 1.f, 0.f, "");
		configInput(FM_INPUT, "");
		configInput(PITCH_INPUT, "");
		configInput(SYNC_INPUT, "");
		configInput(PWM_INPUT, "");
		configOutput(SIN_OUTPUT, "");
		configOutput(SQR_OUTPUT, "");
	}

	void process(const ProcessArgs& args) override {
		// Compute the frequency from the pitch parameter and input
		float pitch = params[FREQ_PARAM].getValue();
		pitch += inputs[PITCH_INPUT].getVoltage();
		// The default frequency is C4 = 261.6256f
		float freq = dsp::FREQ_C4 * std::pow(2.f, pitch);

		// Accumulate the phase
		phase += freq * args.sampleTime;
		if (phase >= 1.f)
			phase -= 1.f;

		// Compute the sine output
		float sine = std::sin(2.f * M_PI * phase);
		// Audio signals are typically +/-5V
		// https://vcvrack.com/manual/VoltageStandards
		outputs[SIN_OUTPUT].setVoltage(5.f * sine);
	}
};


struct Osc1Widget : ModuleWidget {
	Osc1Widget(Osc1* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Osc1.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addParam(createParamCentered<RoundHugeBlackKnob>(mm2px(Vec(22.905, 29.808)), module, Osc1::FREQ_PARAM));
		addParam(createParamCentered<RoundLargeBlackKnob>(mm2px(Vec(22.862, 56.388)), module, Osc1::PW_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(6.607, 80.603)), module, Osc1::FMCV_PARAM));
		addParam(createParamCentered<LEDButton>(mm2px(Vec(17.444, 80.603)), module, Osc1::LFM_PARAM));
		addParam(createParamCentered<LEDButton>(mm2px(Vec(28.282, 80.603)), module, Osc1::SOFT_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(39.118, 80.603)), module, Osc1::PWMCV_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(6.607, 96.859)), module, Osc1::FM_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(17.444, 96.859)), module, Osc1::PITCH_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(28.282, 96.859)), module, Osc1::SYNC_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(39.15, 96.859)), module, Osc1::PWM_INPUT));

		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(6.607, 113.115)), module, Osc1::SIN_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(39.119, 113.115)), module, Osc1::SQR_OUTPUT));

		//addChild(createLightCentered<SmallLight>(mm2px(Vec(31.089, 16.428)), module, Osc1::FREQ_LIGHT));
	}
};


Model* modelOsc1 = createModel<Osc1, Osc1Widget>("Osc1");
//createModel<ModuleType, WidgetType>(pluginSlug, moduleSlug)


