// Homodyne family expander bus
// Kurkesmurfer
// License: GPL-3.0-or-later

#pragma once

#include "plugin.hpp"

namespace homodyne {

// The bus travels from left to right through adjacent Homodyne modules. Each
// processing stage replaces the signal it owns and invalidates anything that
// was derived from the previous value. This makes the physical rack order the
// signal-flow diagram while allowing QUADOSC to sit anywhere before DEMOD.
struct BusMessage {
    static constexpr uint32_t MAGIC = 0x484f4d32; // "HOM2"

    enum Valid : uint32_t {
        MONITOR  = 1u << 0,
        XY       = 1u << 1,
        REFERENCE = 1u << 2,
        DETECTOR = 1u << 3,
        PITCH    = 1u << 4,
        POST_GAIN = 1u << 5
    };

    uint32_t magic = MAGIC;
    uint32_t valid = 0;
    float monitor = 0.f;
    float x = 0.f;
    float y = 0.f;
    float i = 0.f;
    float q = 0.f;
    float xPrime = 0.f;
    float yPrime = 0.f;
    float pitch = 0.f;
    float postGain = 1.f;

    bool has(Valid field) const { return (valid & field) != 0; }

    void setMonitor(float voltage) {
        monitor = voltage;
        valid = (valid | MONITOR) & ~(XY | DETECTOR | POST_GAIN);
    }

    void setPreamp(float voltage, float filterGain) {
        monitor = voltage;
        postGain = filterGain;
        valid = (valid | MONITOR | POST_GAIN) & ~(XY | DETECTOR);
    }

    void setXY(float xVoltage, float yVoltage) {
        x = xVoltage;
        y = yVoltage;
        valid = (valid | XY) & ~DETECTOR;
    }

    void setReference(float iVoltage, float qVoltage, float pitchVoltage) {
        i = iVoltage;
        q = qVoltage;
        pitch = pitchVoltage;
        valid |= REFERENCE | PITCH;
    }

    void setDetector(float xVoltage, float yVoltage) {
        xPrime = xVoltage;
        yPrime = yVoltage;
        valid |= DETECTOR;
    }
};

struct HomodyneModule : Module {
#ifndef METAMODULE
    // Every VCV family module owns the receive buffers on its left edge. The
    // module to its left writes into leftExpander.producerMessage and requests
    // the flip. MetaModule intentionally compiles only the no-op branch below.
    BusMessage leftMessages[2];

    HomodyneModule() {
        leftExpander.producerMessage = &leftMessages[0];
        leftExpander.consumerMessage = &leftMessages[1];
    }

    BusMessage receiveBus() const {
        engine::Module* neighbor = leftExpander.module;
        if (!neighbor || neighbor->isBypassed() || !isFamilyModel(neighbor->model) ||
            !leftExpander.consumerMessage)
            return {};
        const BusMessage* message =
            static_cast<const BusMessage*>(leftExpander.consumerMessage);
        return message->magic == BusMessage::MAGIC ? *message : BusMessage{};
    }

    void sendBus(const BusMessage& message) {
        engine::Module* neighbor = rightExpander.module;
        if (!neighbor || neighbor->isBypassed() || !isFamilyModel(neighbor->model) ||
            !neighbor->leftExpander.producerMessage)
            return;
        BusMessage* destination =
            static_cast<BusMessage*>(neighbor->leftExpander.producerMessage);
        *destination = message;
        neighbor->leftExpander.requestMessageFlip();
    }

    bool busOutputConnected() const {
        engine::Module* neighbor = rightExpander.module;
        return neighbor && !neighbor->isBypassed() && isFamilyModel(neighbor->model);
    }

    void setBipolarActivity(int firstLight, float voltage, bool connected,
                            float sampleTime) {
        // A dim dual-colour glow means "normal present" even when the signal
        // is at zero. Activity then brightens the matching polarity.
        float idle = connected ? 0.035f : 0.f;
        float positive = connected ? clamp(voltage / 5.f, 0.f, 1.f) : 0.f;
        float negative = connected ? clamp(-voltage / 5.f, 0.f, 1.f) : 0.f;
        lights[firstLight].setBrightnessSmooth(std::max(idle, positive), sampleTime);
        lights[firstLight + 1].setBrightnessSmooth(std::max(idle, negative), sampleTime);
    }
#else
    BusMessage receiveBus() const { return {}; }
    void sendBus(const BusMessage&) {}
    bool busOutputConnected() const { return false; }
    void setBipolarActivity(int, float, bool, float) {}
#endif

private:
#ifndef METAMODULE
    static bool isFamilyModel(const Model* model) {
        return model == modelAmp || model == modelBandf || model == modelQuadosc ||
               model == modelDemod || model == modelHilbert || model == modelPolar;
    }
#endif
};

} // namespace homodyne
