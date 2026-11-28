#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

// Jelly effect: only the VISUAL layer (m_mainLayer) is scaled.
// The player's own scale, position and collision rectangles are never touched,
// so the hitbox stays exactly the same.
class $modify(JellyPlayer, PlayerObject) {
	struct Fields {
		float amp = 0.f;        // + = stretched tall, - = squashed flat
		float vel = 0.f;        // spring velocity
		float appliedX = 1.f;   // multiplier we applied last tick (so we can undo it)
		float appliedY = 1.f;
		bool wasOnGround = true;
	};

	void resetJelly() {
		m_fields->amp = 0.f;
		m_fields->vel = 0.f;
		m_fields->wasOnGround = m_isOnGround;
	}

	void update(float dt) {
		CCNode* layer = m_mainLayer;

		// 1) undo last tick's jelly so the game always works with its own scale
		if (layer && (m_fields->appliedX != 1.f || m_fields->appliedY != 1.f)) {
			layer->setScaleX(layer->getScaleX() / m_fields->appliedX);
			layer->setScaleY(layer->getScaleY() / m_fields->appliedY);
			m_fields->appliedX = 1.f;
			m_fields->appliedY = 1.f;
		}

		double vyBefore = m_yVelocity;
		PlayerObject::update(dt);

		if (!layer || dt <= 0.f) return;

		// 2) wave mode and strength 0 = no jelly
		float s = static_cast<float>(Mod::get()->getSettingValue<double>("strength"));
		if (m_isDart || s <= 0.f) {
			this->resetJelly();
			return;
		}

		// 3) kicks on takeoff / landing
		bool ground = m_isOnGround;
		float fallNorm = std::clamp(static_cast<float>(std::fabs(vyBefore)) / 12.f, 0.f, 1.2f);
		if (ground && !m_fields->wasOnGround) {
			m_fields->vel -= fallNorm * 7.f * s;   // landing squash
		} else if (!ground && m_fields->wasOnGround && std::fabs(m_yVelocity) > 1.0) {
			m_fields->vel += 4.f * s;               // takeoff stretch
		}
		m_fields->wasOnGround = ground;

		// 4) spring toward a speed-based stretch (0 on the ground)
		float airNorm = std::clamp(static_cast<float>(std::fabs(m_yVelocity)) / 12.f, 0.f, 1.2f);
		float target = ground ? 0.f : airNorm * 0.1f * s;
		float step = std::min(dt, 1.f / 30.f);
		float acc = 320.f * (target - m_fields->amp) - 14.f * m_fields->vel;
		m_fields->vel += acc * step;
		m_fields->amp += m_fields->vel * step;
		m_fields->amp = std::clamp(m_fields->amp, -0.45f, 0.45f);

		// 5) apply to the visual layer only
		float sy = 1.f + m_fields->amp;
		float sx = 1.f - m_fields->amp * 0.6f;
		layer->setScaleX(layer->getScaleX() * sx);
		layer->setScaleY(layer->getScaleY() * sy);
		m_fields->appliedX = sx;
		m_fields->appliedY = sy;
	}
};
