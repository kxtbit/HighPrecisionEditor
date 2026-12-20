// ReSharper disable CppHidingFunction
// ReSharper disable CppParameterMayBeConst
#include <Geode/Geode.hpp>

using namespace geode::prelude;

std::string patchSaveString(std::string save, CCObject* self, std::string (*patcher)(CCObject*, const int, std::string)) {
	size_t pos = 0;
	std::stringstream out;
	char c;
	bool first = true;
	while (pos < save.size()) {
		if (first) {
			first = false;
		} else {
			out << ',';
		}
		size_t key_start = pos;
		do {
			c = save[pos++];
			if (pos >= save.size()) {
				log::warn("Object string ended prematurely, will abort processing of this save string");
				return save;
			}
		} while (c != ',');

		std::string keyStr = std::string(
			save.data() + key_start,
			std::min(pos - key_start - 1, save.size() - key_start));
		auto keyResult = utils::numFromString<int>(keyStr);
		if (!keyResult.isOk()) {
			log::warn("Failed to parse object string key {}, will abort processing of this save string", keyStr);
			return save;
		}
		const int key = keyResult.unwrap();
		out << key << ',';

		size_t val_start = pos;
		do {
			c = save[pos++];
			if (pos >= save.size()) {
				pos++;
				break;
			}
		} while (c != ',');

		out << patcher(self, key, std::string(save.data() + val_start, std::min(pos - val_start - 1, save.size() - val_start)));
	}

	return out.str();
}

bool precisionPosition = true;
bool precisionRotation = true;
bool precisionScale = true;
bool precisionParams = true;
bool decimalMoveParams = true;
enum class AreaTriggerSmallStepMode : int {
	Disabled = -1,
	DefaultOff = 1,
	DefaultOn = 2,
	AlwaysOn = -2,
	Invalid = -3,
};
AreaTriggerSmallStepMode parseAreaTriggerSmallStepToggle(const std::string& s) {
	if (s == "Disabled") {
		return AreaTriggerSmallStepMode::Disabled;
	} else if (s == "Default Off") {
		return AreaTriggerSmallStepMode::DefaultOff;
	} else if (s == "Default On") {
		return AreaTriggerSmallStepMode::DefaultOn;
	} else if (s == "Always On") {
		return AreaTriggerSmallStepMode::AlwaysOn;
	}
	return AreaTriggerSmallStepMode::Invalid;
}
auto areaTriggerSmallStepMode = AreaTriggerSmallStepMode::DefaultOff;
bool sliderInputs = true;
bool fixedPlaytestReset = false;
bool miscEditorFixes = true;
bool miscUIFixes = false;

bool areaTriggerSmallStepState = false;

$execute {
	precisionPosition = Mod::get()->getSettingValue<bool>("full-precision-object-position");
	precisionRotation = Mod::get()->getSettingValue<bool>("full-precision-object-rotation");
	precisionScale = Mod::get()->getSettingValue<bool>("full-precision-object-scale");
	precisionParams = Mod::get()->getSettingValue<bool>("full-precision-trigger-parameters");
	decimalMoveParams = Mod::get()->getSettingValue<bool>("allow-decimal-move-parameters");
	areaTriggerSmallStepMode = parseAreaTriggerSmallStepToggle(Mod::get()->getSettingValue<std::string>("area-trigger-small-step"));
	sliderInputs = Mod::get()->getSettingValue<bool>("enable-slider-inputs");
	fixedPlaytestReset = Mod::get()->getSettingValue<bool>("fixed-playtest-reset");
	miscEditorFixes = Mod::get()->getSettingValue<bool>("misc-editor-fixes");
	miscUIFixes = Mod::get()->getSettingValue<bool>("misc-ui-fixes");
	listenForSettingChanges<bool>("full-precision-object-position", [](bool value) {
		precisionPosition = value;
	});
	listenForSettingChanges<bool>("full-precision-object-rotation", [](bool value) {
		precisionRotation = value;
	});
	listenForSettingChanges<bool>("full-precision-object-scale", [](bool value) {
		precisionScale = value;
	});
	listenForSettingChanges<bool>("full-precision-trigger-parameters", [](bool value) {
		precisionParams = value;
	});
	listenForSettingChanges<bool>("allow-decimal-move-parameters", [](bool value) {
		decimalMoveParams = value;
	});
	listenForSettingChanges<std::string>("area-trigger-small-step", [](std::string value) {
		areaTriggerSmallStepMode = parseAreaTriggerSmallStepToggle(value);
	});
	listenForSettingChanges<bool>("enable-slider-inputs", [](bool value) {
		sliderInputs = value;
	});
	listenForSettingChanges<bool>("fixed-playtest-reset", [](bool value) {
		fixedPlaytestReset = value;
	});
	listenForSettingChanges<bool>("misc-editor-fixes", [](bool value) {
		miscEditorFixes = value;
	});
	listenForSettingChanges<bool>("misc-ui-fixes", [](bool value) {
		miscUIFixes = value;
	});

	switch (areaTriggerSmallStepMode) {
		case AreaTriggerSmallStepMode::Disabled:
		case AreaTriggerSmallStepMode::DefaultOff:
			areaTriggerSmallStepState = false;
			break;
		case AreaTriggerSmallStepMode::DefaultOn:
		case AreaTriggerSmallStepMode::AlwaysOn:
			areaTriggerSmallStepState = true;
			break;
		default:
			log::warn("Invalid mode for the area trigger small step toggle");
			break;
	}
}

#include <Geode/modify/GameObject.hpp>
class $modify(PrecisionGameObject, GameObject) {
	struct Fields {
		bool hasRecordedPosition = false;
		CCPoint recordedPosition;
	};
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = GameObject::getSaveString(layer);
		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionGameObject*) rawSelf;
			switch (key) {
				case 2:
					if (!precisionPosition) return orig;
					return fmt::format("{}", self->getPositionX());
				case 3:
					if (!precisionPosition) return orig;
					return fmt::format("{}", self->getPositionY() - 90);
				case 32:
					if (!precisionScale) return orig;
					return fmt::format("{}", std::max(self->m_scaleX, self->m_scaleY));
				case 6:
				case 131:
					if (!precisionRotation) return orig;
					return fmt::format("{}", self->m_fRotationX);
				case 132:
					if (!precisionRotation) return orig;
					return fmt::format("{}", self->m_fRotationY);
				case 128:
					if (!precisionScale) return orig;
					return fmt::format("{}", self->m_scaleX);
				case 129:
					if (!precisionScale) return orig;
					return fmt::format("{}", self->m_scaleY);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/EffectGameObject.hpp>
class $modify(PrecisionEffectObject, EffectGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = EffectGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionEffectObject*) rawSelf;
			switch (key) {
					//trigger common
				case 10: //also used as random trigger chance
					return fmt::format("{}", self->m_duration);
				case 85:
					return fmt::format("{}", self->m_easingRate);

					//move trigger
				case 28: //also used by camera offset and guide triggers
					return fmt::format("{}", self->m_moveOffset.x);
				case 29: //also used by camera offset and guide triggers
					return fmt::format("{}", self->m_moveOffset.y);
				case 143:
					return fmt::format("{}", self->m_moveModX);
				case 144:
					return fmt::format("{}", self->m_moveModY);

					//rotate trigger
				case 68: //also used by camera rotate trigger
					return fmt::format("{}", self->m_rotationDegrees);
				case 402:
					return fmt::format("{}", self->m_rotationOffset);

					//pulse trigger
				case 45:
					return fmt::format("{}", self->m_fadeInDuration);
				case 46:
					return fmt::format("{}", self->m_holdDuration);
				case 47:
					return fmt::format("{}", self->m_fadeOutDuration);

					//alpha trigger
				case 35:
					return fmt::format("{}", self->m_opacity);

					//shake trigger
				case 75:
					return fmt::format("{}", self->m_shakeStrength);
				case 84:
					return fmt::format("{}", self->m_shakeInterval);

					//follow trigger
				case 72:
					return fmt::format("{}", self->m_followXMod);
				case 73:
					return fmt::format("{}", self->m_followYMod);

					//follow player y trigger
				case 90:
					return fmt::format("{}", self->m_followYSpeed);
				case 91:
					return fmt::format("{}", self->m_followYDelay);
				case 105:
					return fmt::format("{}", self->m_followYMaxSpeed);

					//camera zoom trigger
				case 371: //also used by camera guide
					return fmt::format("{}", self->m_zoomValue);

					//camera mode trigger
				case 114:
					return fmt::format("{}", self->m_cameraPaddingValue);

					//timewarp trigger
				case 120:
					return fmt::format("{}", self->m_timeWarpTimeMod);

					//gravity trigger
				case 148:
					return fmt::format("{}", self->m_gravityValue);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/TransformTriggerGameObject.hpp>
class $modify(PrecisionTransformTrigger, TransformTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = TransformTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionTransformTrigger*) rawSelf;
			switch (key) {
					//scale trigger
				case 150:
					return fmt::format("{}", self->m_objectScaleX);
				case 151:
					return fmt::format("{}", self->m_objectScaleY);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/KeyframeAnimTriggerObject.hpp>
class $modify(PrecisionKeyframeAnimTrigger, KeyframeAnimTriggerObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = KeyframeAnimTriggerObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionKeyframeAnimTrigger*) rawSelf;
			switch (key) {
				case 520:
					return fmt::format("{}", self->m_timeMod);
				case 521:
					return fmt::format("{}", self->m_positionXMod);
				case 545:
					return fmt::format("{}", self->m_positionYMod);
				case 522:
					return fmt::format("{}", self->m_rotationMod);
				case 523:
					return fmt::format("{}", self->m_scaleXMod);
				case 546:
					return fmt::format("{}", self->m_scaleYMod);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/KeyframeGameObject.hpp>
class $modify(PrecisionKeyframeGameObject, KeyframeGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = KeyframeGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionKeyframeGameObject*) rawSelf;
			switch (key) {
				case 557:
					return fmt::format("{}", self->m_spawnDelay);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/GradientTriggerObject.hpp>
class $modify(PrecisionGradientTrigger, GradientTriggerObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = GradientTriggerObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionGradientTrigger*) rawSelf;
			switch (key) {
				case 456:
					return fmt::format("{}", self->m_previewOpacity);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/CameraTriggerGameObject.hpp>
class $modify(PrecisionCameraTrigger, CameraTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = CameraTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionCameraTrigger*) rawSelf;
			switch (key) {
				case 213:
					return fmt::format("{}", self->m_followEasing);
				case 454:
					return fmt::format("{}", self->m_velocityModifier);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/ItemTriggerGameObject.hpp>
class $modify(PrecisionItemTrigger, ItemTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = ItemTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionItemTrigger*) rawSelf;
			switch (key) {
				case 479:
					return fmt::format("{}", self->m_mod1);
				case 483:
					return fmt::format("{}", self->m_mod2);
				case 484:
					return fmt::format("{}", self->m_tolerance);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/SFXTriggerGameObject.hpp>
class $modify(PrecisionSFXTrigger, SFXTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = SFXTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionSFXTrigger*) rawSelf;
			switch (key) {
				case 406: //also used by song trigger
					return fmt::format("{}", self->m_volume);
				case 421:
					return fmt::format("{}", self->m_volumeNear);
				case 422:
					return fmt::format("{}", self->m_volumeMedium);
				case 423:
					return fmt::format("{}", self->m_volumeFar);
				case 434:
					return fmt::format("{}", self->m_minInterval);
				case 490:
					return fmt::format("{}", self->m_soundDuration);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/TimerTriggerGameObject.hpp>
class $modify(PrecisionTimerTrigger, TimerTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = TimerTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionTimerTrigger*) rawSelf;
			switch (key) {
				case 467:
					return fmt::format("{}", self->m_startTime);
				case 473: //also used by time event trigger
					return fmt::format("{}", self->m_targetTime);
				case 470:
					return fmt::format("{}", self->m_timeMod);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/SpawnTriggerGameObject.hpp>
class $modify(PrecisionSpawnTrigger, SpawnTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = SpawnTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionSpawnTrigger*) rawSelf;
			switch (key) {
				case 63:
					return fmt::format("{}", self->m_spawnDelay);
				case 556:
					return fmt::format("{}", self->m_delayRange);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/SequenceTriggerGameObject.hpp>
class $modify(PrecisionSequenceTrigger, SequenceTriggerGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = SequenceTriggerGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionSequenceTrigger*) rawSelf;
			switch (key) {
				case 437:
					return fmt::format("{}", self->m_minInt);
				case 438:
					return fmt::format("{}", self->m_reset);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/SpawnParticleGameObject.hpp>
class $modify(PrecisionSpawnParticle, SpawnParticleGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = SpawnParticleGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionSpawnParticle*) rawSelf;
			switch (key) {
				case 554:
					return fmt::format("{}", self->m_scale);
				case 555:
					return fmt::format("{}", self->m_scaleVariance);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/RotateGameplayGameObject.hpp>
class $modify(PrecisionRotateGameplay, RotateGameplayGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = RotateGameplayGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionRotateGameplay*) rawSelf;
			switch (key) {
				case 582:
					return fmt::format("{}", self->m_velocityModX);
				case 583:
					return fmt::format("{}", self->m_velocityModY);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/GameOptionsTrigger.hpp>
class $modify(PrecisionGameOptions, GameOptionsTrigger) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = GameOptionsTrigger::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionGameOptions*) rawSelf;
			switch (key) {
				case 574:
					return fmt::format("{}", self->m_respawnTime);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/TeleportPortalObject.hpp>
class $modify(PrecisionTeleportPortal, TeleportPortalObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = TeleportPortalObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionTeleportPortal*) rawSelf;
			switch (key) {
				case 348:
					return fmt::format("{}", self->m_redirectForceMin);
				case 349:
					return fmt::format("{}", self->m_redirectForceMax);
				case 350:
					return fmt::format("{}", self->m_redirectForceMod);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/ShaderGameObject.hpp>
class $modify(PrecisionShaderGameObject, ShaderGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = ShaderGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionShaderGameObject*) rawSelf;
			switch (key) {
				case 175:
					return fmt::format("{}", self->m_speed);
				case 176:
					return fmt::format("{}", self->m_strength);
				case 179:
					return fmt::format("{}", self->m_waveWidth);
				case 180:
					return fmt::format("{}", self->m_targetX);
				case 189:
					return fmt::format("{}", self->m_targetY);
				case 181:
					return fmt::format("{}", self->m_fadeIn);
				case 182:
					return fmt::format("{}", self->m_fadeOut);
				case 177:
					return fmt::format("{}", self->m_timeOff);
				case 512:
					return fmt::format("{}", self->m_maxSize);
				case 290:
					return fmt::format("{}", self->m_screenOffsetX);
				case 291:
					return fmt::format("{}", self->m_screenOffsetY);
				case 183:
					return fmt::format("{}", self->m_inner);
				case 191:
					return fmt::format("{}", self->m_outer);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/ForceBlockGameObject.hpp>
class $modify(PrecisionForceBlock, ForceBlockGameObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = ForceBlockGameObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionForceBlock*) rawSelf;
			switch (key) {
				case 149:
					return fmt::format("{}", self->m_force);
				case 526:
					return fmt::format("{}", self->m_minForce);
				case 527:
					return fmt::format("{}", self->m_maxForce);

				default:
					return orig;
			}
		});
	}
};
#include <Geode/modify/EnterEffectObject.hpp>
class $modify(PrecisionEnterEffect, EnterEffectObject) {
	std::string getSaveString(GJBaseGameLayer* layer) override {
		std::string save = EnterEffectObject::getSaveString(layer);
		if (!precisionParams) return save;

		return patchSaveString(save, this, [](CCObject* rawSelf, const int key, std::string orig) {
			auto self = (PrecisionEnterEffect*) rawSelf;
			switch (key) {
				//area triggers and enter effect triggers
				//these triggers seemingly do not use EffectGameObject::easingRate
				//they have their own values for both in and out
				case 243:
					return fmt::format("{}", self->m_easingInRate);
				case 249:
					return fmt::format("{}", self->m_easingOutRate);

				case 233:
					return fmt::format("{}", self->m_areaScaleX);
				case 234:
					return fmt::format("{}", self->m_areaScaleXVariance);
				case 235:
					return fmt::format("{}", self->m_areaScaleY);
				case 236:
					return fmt::format("{}", self->m_areaScaleYVariance);
				case 270:
					return fmt::format("{}", self->m_areaRotation);
				case 271:
					return fmt::format("{}", self->m_areaRotationVariance);
				case 275:
					return fmt::format("{}", self->m_toOpacity);
				case 286:
					return fmt::format("{}", self->m_fromOpacity);

				case 263:
					return fmt::format("{}", self->m_modFront);
				case 264:
					return fmt::format("{}", self->m_modBack);
				case 282:
					return fmt::format("{}", self->m_deadzone);
				case 265:
					return fmt::format("{}", self->m_areaTint);
				case 288:
					return fmt::format("{}", self->m_relativeFade);

				case 285: //what does this even do???
					return fmt::format("{}", self->m_property285);

				//unfortunately most of the properties for these triggers are integer-only
				//so there is no way to do fractional movements like with the move trigger
				//however, they ARE internally stored in small step units (1/30 of a block)
				//the UI is just hardcoded to always display in 1/10 of a block normally

				default:
					return orig;
			}
		});
	}
};

#include <Geode/modify/LevelEditorLayer.hpp>
class $modify(PrecisionEditorLayer, LevelEditorLayer) {
	$override
	void onPlaytest() {
		if (fixedPlaytestReset) {
			for (GameObject* object : CCArrayExt<GameObject>(m_objects)) {
				auto p_object = static_cast<PrecisionGameObject*>(object); // NOLINT(*-pro-type-static-cast-downcast)
				p_object->m_fields->recordedPosition = p_object->getPosition();
				p_object->m_fields->hasRecordedPosition = true;
			}
		}
		return LevelEditorLayer::onPlaytest();
	}
	$override
	void onStopPlaytest() {
		LevelEditorLayer::onStopPlaytest();
		if (fixedPlaytestReset) {
			for (GameObject* object : CCArrayExt<GameObject>(m_objects)) {
				auto p_object = static_cast<PrecisionGameObject*>(object); // NOLINT(*-pro-type-static-cast-downcast)
				if (p_object->m_fields->hasRecordedPosition) {
					p_object->m_fields->hasRecordedPosition = false;
					//probably should do removeFromSection and addToSection here but the movement should be tiny anyway
					p_object->setPosition(p_object->m_fields->recordedPosition);
				}
			}
		}
	}
};

#include <Geode/modify/SetupTriggerPopup.hpp>
class $modify(PrecisionTriggerPopup, SetupTriggerPopup) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("SetupTriggerPopup::triggerSliderChanged", Priority::Late)) {
			log::error("failed to set hook priority for SetupTriggerPopup::triggerSliderChanged");
		}
		#if defined(GEODE_IS_MACOS) || defined(GEODE_IS_IOS)
		if (!self.setHookPriorityPost("SetupTriggerPopup::textChanged", Priority::Late)) {
			log::error("failed to set hook priority for SetupTriggerPopup::textChanged");
		}
		#endif
	}

	void updateInputNode(int property, float value) override {
		SetupTriggerPopup::updateInputNode(property, value);
		if (!precisionParams) return;

		auto inputNode = (CCTextInputNode*) m_inputNodes->objectForKey(property);
		if (inputNode == nullptr || inputNode->m_textField == nullptr) {
			//log::info("skipped input node due to null text field");
			return;
		}
		const std::string newStr = fmt::format("{}", value);
		const std::string oldStr = inputNode->getString();
		auto oldResult = utils::numFromString<float>(oldStr);
		//log::info("update input node {} -> {}", oldStr, newStr);
		if (!oldResult.isOk() || oldResult.unwrap() != value || newStr.size() < oldStr.size()) {
			inputNode->setString(newStr);
		}
	}

	CCArray* createValueControlAdvanced(int property,
										std::string label, // NOLINT(*-unnecessary-value-param)
										cocos2d::CCPoint position, // NOLINT(*-unnecessary-value-param)
										float scale,
										bool noSlider,
										InputValueType valueType,
										int length,
										bool arrows,
										float sliderMin,
										float sliderMax,
										int page,
										int group,
										GJInputStyle inputStyle,
										int decimalPlaces,
										bool allowDisable) {
		switch (property) {
			//move trigger
			case 28:
			case 29:
			case 97:
				if (!decimalMoveParams) break;
				//log::info("overrode {} to float input", label);
				valueType = InputValueType::Float;
				decimalPlaces = -1;
				break;

			//area triggers
			case 218:
			case 219:
			case 220:
			case 221:
			case 222:
			case 223:
			//case 231:
			//case 232:
			//case 233:
			//case 234:
			//case 235:
			//case 236:
			case 237:
			case 238:
			case 239:
			case 240:
			case 252:
			case 253:
				if (!precisionParams) break;
				valueType = InputValueType::Float;
				//this is a hack, this value doesn't mean anything
				//it just serves as a marker that the number needs to round to the nearest third
				decimalPlaces = -2;
				break;
			default: break;
		}
		return SetupTriggerPopup::createValueControlAdvanced(property,
															 std::move(label),
															 position,
															 scale,
															 noSlider,
															 valueType,
															 length,
															 arrows,
															 sliderMin,
															 sliderMax,
															 page,
															 group,
															 inputStyle,
															 decimalPlaces,
															 allowDisable);
	}
	float getTruncatedValueHook(float value, int decimalPlaces) {
		if (!precisionParams) return SetupTriggerPopup::getTruncatedValue(value, std::abs(decimalPlaces));

		if (decimalPlaces == -2) {
			value = roundf(value * 3.0f) / 3.0f;
			value += copysignf(0.01f, value); //add tiny epsilon value to get around precision issues truncating to int later
		} else if (decimalPlaces != 0) {
			//log::info("overrode truncation of {} from {} places", value, decimalPlaces);
			return value;
		}
		return SetupTriggerPopup::getTruncatedValue(value, std::abs(decimalPlaces));
	}
	#ifndef GEODE_IS_IOS
	float getTruncatedValue(float value, int decimalPlaces) {
		return getTruncatedValueHook(value, decimalPlaces);
	}
	#endif

	#if defined(GEODE_IS_MACOS) || defined(GEODE_IS_IOS)
	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return SetupTriggerPopup::textChanged(inputNode);

		if (m_disableTextDelegate) return;

		int property = inputNode->getTag();
		std::string str = inputNode->getString();
		float value = getTruncatedValueHook(utils::numFromString<float>(str).unwrapOr(0), inputNode->m_decimalPlaces);

		updateInputValue(property, value);
		m_triggerValues->setObject(CCFloat::create(value), property);
		valueChanged(property, value);
		updateSlider(property, triggerSliderValueFromValue(property, value));
	}
	#endif

	void triggerSliderChanged(CCObject* param) {
		if (!precisionParams) return SetupTriggerPopup::triggerSliderChanged(param);

		bool oldDisableTextDelegate = m_disableTextDelegate;
		m_disableTextDelegate = true;

		int property = param->getTag();
		float value = ((SliderThumb*) param)->getValue();
		//log::info("triggerSliderChanged: {}", value);

		value = triggerValueFromSliderValue(property, value);
		auto inputNode = (CCTextInputNode*) m_inputNodes->objectForKey(property);
		if (inputNode != nullptr) {
			int places = inputNode->m_decimalPlaces;
			if (places < 0) places = -places - 1;
			//log::info("truncating to {} places", places);

			if (places < 1) {
				value = (float) (int) value;
			} else {
				float scale = std::powf(10.0, (float) places);
				value = std::roundf(value * scale) / scale;
			}
		}
		valueChanged(property, value);
		updateInputNode(property, value);
		m_disableTextDelegate = oldDisableTextDelegate;
	}

	void updateEaseRateLabel() {
		if (!precisionParams) return SetupTriggerPopup::updateEaseRateLabel();

		m_easingRateLabel->setString(fmt::format("{}", m_easingRate).c_str());
	}

	void valuePopupClosed(ConfigureValuePopup* popup, float value) override {
		if (!precisionParams) return SetupTriggerPopup::valuePopupClosed(popup, value);

		int property = popup->getTag();
		if (property == 85) { //easing rate
			m_easingRate = value;
			valueChanged(85, value);
			updateEaseRateLabel();
		} else {
			valueChanged(property, value);
			updateCustomEaseRateLabel(property, value);
		}
	}
};
void updateTriggers(SetupTriggerPopup* popup, auto updater) {
	if (popup->m_gameObject == nullptr) {
		unsigned int count = popup->m_gameObjects->count();
		for (unsigned int i = 0; i < count; i++) {
			auto object = (EffectGameObject*) popup->m_gameObjects->objectAtIndex(i);
			updater(object);
		}
	} else
		updater(popup->m_gameObject);
}
//why did RobTop inexplicably decide to hardcode the UI logic for these triggers specifically
//instead of using the perfectly good existing facilities that already do the same thing???
#include <Geode/modify/SetupCameraOffsetTrigger.hpp>
class $modify(PrecisionSetupCameraOffset, SetupCameraOffsetTrigger) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("SetupCameraOffsetTrigger::textChanged", Priority::Late)) {
			log::error("failed to set hook priority for SetupCameraOffsetTrigger::textChanged");
		}
	}

	void fixedSliderChanged(CCObject* sender) {
		float value = ((SliderThumb*) sender)->getValue() * 10.0f;
		float roundedValue = std::roundf(value * 100.0f) / 100.0f;

		bool oldDisableTextDelegate = m_disableTextDelegate;
		m_disableTextDelegate = true;

		m_moveTime = roundedValue;
		updateDuration();

		std::string displayValue = value == -99999.0f ? "Mixed" : fmt::format("{}", roundedValue);
		m_moveTimeInput->setString(displayValue);

		m_disableTextDelegate = oldDisableTextDelegate;
	}

	bool init(CameraTriggerGameObject* p0, CCArray* p1) {
		if (!SetupCameraOffsetTrigger::init(p0, p1)) return false;

		if (miscEditorFixes) {
			//make the slider properly function with two decimal places instead of displaying two but saving all
			m_moveTimeSlider->m_touchLogic->m_thumb->m_pfnSelector = menu_selector(PrecisionSetupCameraOffset::fixedSliderChanged);
		}

		if (!precisionParams) return true;

		auto object = m_gameObject;
		if (object == nullptr) {
			if (m_gameObjects == nullptr || m_gameObjects->count() == 0) return true;
			object = (EffectGameObject*) m_gameObjects->objectAtIndex(0);
			if (object == nullptr) return true;
		}

		if (m_offsetX != -99999 && m_offsetXInput != nullptr)
			m_offsetXInput->setString(fmt::format("{}", object->m_moveOffset.x / 3.0f));
		if (m_offsetY != -99999 && m_offsetYInput != nullptr)
			m_offsetYInput->setString(fmt::format("{}", object->m_moveOffset.y / 3.0f));
		if (m_moveTimeInput != nullptr)
			m_moveTimeInput->setString(fmt::format("{}", m_moveTime));
		return true;
	}

	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return SetupCameraOffsetTrigger::textChanged(inputNode);
		if (m_disableTextDelegate) return;

		std::string str = inputNode->getString();
		float value = utils::numFromString<float>(str).unwrapOr(0);

		int type = inputNode->getTag();
		float sliderValue;

		//log::info("textChanged fired on {} with {}", type, value);
		Slider* slider;
		switch (type) {
			case 0: //X position
				m_offsetX = int(value * 3.0);
				updateMoveCommandPosX();
				sliderValue = std::clamp(float(value / 200.0 + 0.5), 0.0f, 1.0f);
				slider = m_offsetXSlider;
				break;
			case 1: //Y position
				m_offsetY = int(value * 3.0);
				updateMoveCommandPosY();
				sliderValue = std::clamp(float(value / 200.0 + 0.5), 0.0f, 1.0f);
				slider = m_offsetYSlider;
				break;
			case 3: //move time
				if (value == -99999.0) return; //hacky fix for mixed values with NinKaz's Editor Utils
				m_moveTime = value;
				updateDuration();
				sliderValue = std::clamp(float(value / 10.0), 0.0f, 1.0f);
				slider = m_moveTimeSlider;
				break;
			default: return;
		}
		slider->setValue(sliderValue);
	}
};
//side note: this game's code has horrible naming schemes
/*#include <Geode/modify/GJFollowCommandLayer.hpp>
class $modify(PrecisionFollowCommandLayer, GJFollowCommandLayer) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("GJFollowCommandLayer::textChanged", Priority::Late)) {
			log::error("failed to set hook priority for GJFollowCommandLayer::textChanged");
		}
	}

	bool init(EffectGameObject* p0, CCArray* p1) {
		if (!GJFollowCommandLayer::init(p0, p1)) return false;
		if (!precisionParams) return true;

		if (m_xModInput != nullptr)
			m_xModInput->setString(fmt::format("{}", m_xMod));
		if (m_yModInput != nullptr)
			m_yModInput->setString(fmt::format("{}", m_yMod));
		if (m_moveTimeInput != nullptr)
			m_moveTimeInput->setString(fmt::format("{}", m_moveTime));
		return true;
	}

	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return GJFollowCommandLayer::textChanged(inputNode);
		if (m_disableTextDelegate) return;

		std::string str = inputNode->getString();

		int type = inputNode->getTag();
		float sliderValue = 0.0;
		Slider* slider = nullptr;
		switch (type) {
			case 0: { //X modifier
				float value = utils::numFromString<float>(str).unwrapOr(0);
				if (value == -99999.0) return; //hacky fix for mixed values with NinKaz's Editor Utils
				m_xMod = value;
				updateXMod();
				sliderValue = std::clamp(float(value / 2.0 + 0.5), 0.0f, 1.0f);
				slider = m_xModSlider;
				break;
			}
			case 1: { //Y modifier
				float value = utils::numFromString<float>(str).unwrapOr(0);
				if (value == -99999.0) return; //hacky fix for mixed values with NinKaz's Editor Utils
				m_yMod = value;
				updateYMod();
				sliderValue = std::clamp(float(value / 2.0 + 0.5), 0.0f, 1.0f);
				slider = m_yModSlider;
				break;
			}
			case 2: { //target group
				int value = utils::numFromString<int>(str).unwrapOr(0);
				m_targetGroupID = std::max(0, value);
				updateTargetGroupID();
				updateEditorLabel();
				break;
			}
			case 4: { //follow group
				int value = utils::numFromString<int>(str).unwrapOr(0);
				m_followGroupID = std::max(0, value);
				updateTargetGroupID2();
				break;
			}
			case 3: { //duration (3)
				float value = utils::numFromString<float>(str).unwrapOr(0);
				if (value == -99999.0) return; //hacky fix for mixed values with NinKaz's Editor Utils
				m_moveTime = value;
				updateDuration();
				sliderValue = std::clamp(float(value / 10.0), 0.0f, 1.0f);
				slider = m_moveTimeSlider;
				break;
			}
			default: return;
		}
		if (slider != nullptr)
			slider->setValue(sliderValue);
	}
};*/
#include <Geode/modify/ColorSelectPopup.hpp>
class $modify(PrecisionColorSelect, ColorSelectPopup) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("ColorSelectPopup::updateOpacityLabel", Priority::Late)) {
			log::error("failed to set hook priority forColorSelectPopup::updateOpacityLabel");
		}
	}

	struct Fields {
		CCMenu* opacityMenu;
		CCLabelBMFont* newOpacityLabel;
		TextInput* opacityField;
	};

	void fixedSliderChanged(CCObject* sender) {
		float value = ((SliderThumb*) sender)->getValue() * 10.0f;
		float roundedValue = std::roundf(value * 100.0f) / 100.0f;

		bool oldDisableTextDelegate = m_disableTextDelegate;
		m_disableTextDelegate = true;

		m_fadeTime = roundedValue;
		updateDuration();

		std::string displayValue = value == -99999.0f ? "Mixed" : fmt::format("{}", roundedValue);
		m_fadeTimeInput->setString(displayValue);

		m_disableTextDelegate = oldDisableTextDelegate;
	}

	bool init(EffectGameObject* p0, CCArray* p1, ColorAction* p2) {
		if (!ColorSelectPopup::init(p0, p1, p2)) return false;

		if (precisionParams && m_fadeTimeInput != nullptr) {
			m_disableTextDelegate = true;
			m_fadeTimeInput->setString(fmt::format("{}", m_fadeTime));
			m_disableTextDelegate = false;
		}

		if (!sliderInputs) return true;

		if (m_opacityLabel == nullptr) return true;

		m_opacityLabel->setOpacity(0);
		m_fields->opacityMenu = new CCMenu();
		m_fields->opacityMenu->setPosition(m_opacityLabel->getPosition());
		m_fields->opacityMenu->setLayout(RowLayout::create()
										 ->setAutoScale(false)
										 ->setAutoGrowAxis(true)
										 ->setCrossAxisOverflow(true));
		m_fields->opacityMenu->setID("opacity-container"_spr);
		m_mainLayer->addChild(m_fields->opacityMenu);

		m_fields->newOpacityLabel = CCLabelBMFont::create("Opacity:", "goldFont.fnt");
		m_fields->newOpacityLabel->setScale(0.65);
		m_fields->newOpacityLabel->setID("opacity-label"_spr);
		m_fields->opacityMenu->addChild(m_fields->newOpacityLabel);

		m_fields->opacityField = TextInput::create(50, "");
		m_fields->opacityField->setScale(0.8);
		m_fields->opacityField->setID("opacity-field"_spr);
		m_fields->opacityField->setCommonFilter(CommonFilter::Float);
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
		m_fields->opacityField->setCallback([this](const std::string& str) {
			auto result = utils::numFromString<float>(str);
			if (!result.isOk()) return;
			m_opacity = result.unwrap();
			updateOpacity();
		});
		m_fields->opacityMenu->addChild(m_fields->opacityField);

		m_fields->opacityMenu->updateLayout();

		if (miscEditorFixes && m_fadeTimeSlider != nullptr) {
			//make the slider properly function with two decimal places instead of displaying two but saving all
			m_fadeTimeSlider->m_touchLogic->m_thumb->m_pfnSelector = menu_selector(PrecisionColorSelect::fixedSliderChanged);
		}

		return true;
	}
	void updateOpacityLabel() {
		if (!precisionParams && !sliderInputs) return ColorSelectPopup::updateOpacityLabel();

		if (m_opacityLabel == nullptr || m_fields->opacityField == nullptr) return;
		if (!sliderInputs) {
			m_opacityLabel->setString(fmt::format("Opacity: {}", m_opacity).c_str());
			return;
		}
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
	}

	#ifdef GEODE_IS_MACOS
	void onDefault(CCObject* sender) {
		ColorSelectPopup::onDefault(sender);

		if ((!precisionParams && !sliderInputs) || !m_gameObject) return;
		if (m_opacityLabel == nullptr || m_fields->opacityField == nullptr) return;

		if (!sliderInputs) {
			m_opacityLabel->setString(fmt::format("Opacity: {}", m_opacity).c_str());
			return;
		}
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
	}

	void sliderChanged(CCObject* sender) {
		ColorSelectPopup::sliderChanged(sender);

		if ((!precisionParams && !sliderInputs) || sender->getTag() != 2) return;
		if (m_opacityLabel == nullptr || m_fields->opacityField == nullptr) return;

		if (!sliderInputs) {
			m_opacityLabel->setString(fmt::format("Opacity: {}", m_opacity).c_str());
			return;
		}
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
	}
	#endif

	void textChanged(CCTextInputNode* inputNode) override {
		//i am too lazy to rewrite all that logic
		ColorSelectPopup::textChanged(inputNode);
		if (!precisionParams) return;
		if (m_disableTextDelegate) return;

		int type = inputNode->getTag();
		if (type == 5) { //fade time
			float value = utils::numFromString<float>(inputNode->getString()).unwrapOr(0);
			m_fadeTime = value;
			updateDuration();
			m_fadeTimeSlider->setValue(std::clamp(float(value / 10.0), 0.0f, 1.0f));
		}
	}
};
#include <Geode/modify/SetupPulsePopup.hpp>
class $modify(PrecisionPulsePopup, SetupPulsePopup) {
	bool init(EffectGameObject* p0, CCArray* p1) {
		if (!SetupPulsePopup::init(p0, p1)) return false;
		if (!precisionParams) return true;

		bool oldDisableTextDelegate = m_disableTextDelegate;
		m_disableTextDelegate = true;

		if (m_fadeInInput != nullptr)
			m_fadeInInput->setString(fmt::format("{}", m_fadeInTime));
		if (m_holdInput != nullptr)
			m_holdInput->setString(fmt::format("{}", m_holdTime));
		if (m_fadeOutInput != nullptr)
			m_fadeOutInput->setString(fmt::format("{}", m_fadeOutTime));

		m_disableTextDelegate = oldDisableTextDelegate;

		return true;
	}

	void textChanged(CCTextInputNode* inputNode) override {
		//i am still too lazy to rewrite all that logic
		SetupPulsePopup::textChanged(inputNode);
		if (!precisionParams) return;
		if (m_disableTextDelegate) return;

		int type = inputNode->getTag();
		switch (type) {
			case 8: { //fade in time
				float value = utils::numFromString<float>(inputNode->getString()).unwrapOr(0);
				m_fadeInTime = value;
				updateFadeInTime();
				m_fadeInSlider->setValue(std::clamp(float(value / 10.0), 0.0f, 1.0f));
				break;
			}
			case 9: { //hold time
				float value = utils::numFromString<float>(inputNode->getString()).unwrapOr(0);
				m_holdTime = value;
				updateHoldTime();
				m_holdSlider->setValue(std::clamp(float(value / 10.0), 0.0f, 1.0f));
				break;
			}
			case 10: { //fade out time
				float value = utils::numFromString<float>(inputNode->getString()).unwrapOr(0);
				m_fadeOutTime = value;
				updateFadeOutTime();
				m_fadeOutSlider->setValue(std::clamp(float(value / 10.0), 0.0f, 1.0f));
				break;
			}
			default: break;
		}
	}
};
#include <Geode/modify/SetupOpacityPopup.hpp>
class $modify(PrecisionOpacityPopup, SetupOpacityPopup) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("SetupOpacityPopup::textChanged", Priority::Late)) {
			log::error("failed to set hook priority for SetupOpacityPopup::textChanged");
		}
		if (!self.setHookPriorityPost("SetupOpacityPopup::updateOpacityLabel", Priority::Late)) {
			log::error("failed to set hook priority for SetupOpacityPopup::updateOpacityLabel");
		}
	}

	struct Fields {
		CCLabelBMFont* newOpacityLabel;
		TextInput* opacityField;
	};

	bool init(EffectGameObject* p0, CCArray* p1) {
		if (!SetupOpacityPopup::init(p0, p1)) return false;

		if (precisionParams && m_fadeTimeInput != nullptr)
			m_fadeTimeInput->setString(fmt::format("{}", m_fadeTime));

		if (miscUIFixes && m_fadeTimeSlider != nullptr
				&& m_fadeTimeSlider->m_groove != nullptr
				&& m_fadeTimeSlider->m_touchLogic != nullptr
				&& m_fadeTimeSlider->m_touchLogic->m_thumb != nullptr) {
			//make the fade time slider the same size as the opacity slider for consistency

			float sliderValue = m_fadeTimeSlider->getValue();
			m_fadeTimeSlider->m_groove->setScale(1.0);
			m_fadeTimeSlider->m_touchLogic->m_length = 200.0;
			m_fadeTimeSlider->m_touchLogic->m_thumb->setScale(1.0);
			m_fadeTimeSlider->setValue(sliderValue);
		}

		if (!sliderInputs) return true;

		m_opacityLabel->setOpacity(0);

		m_fields->newOpacityLabel = CCLabelBMFont::create("Opacity: ", "goldFont.fnt");
		m_fields->newOpacityLabel->setScale(0.7);
		m_fields->newOpacityLabel->setPosition(m_opacityLabel->getPosition());
		m_fields->newOpacityLabel->setAnchorPoint(ccp(1.0f, 0.5f));
		m_fields->newOpacityLabel->setID("opacity-label"_spr);
		m_mainLayer->addChild(m_fields->newOpacityLabel);

		m_fields->opacityField = TextInput::create(70, "");
		m_fields->opacityField->setID("opacity-field"_spr);
		m_fields->opacityField->setZOrder(-1); //make it show behind the slider
		m_fields->opacityField->setPosition(m_fadeTimeInput->getPositionX(), m_opacityLabel->getPositionY());
		m_fields->opacityField->setCommonFilter(CommonFilter::Float);
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
		m_fields->opacityField->setCallback([this](const std::string& str) {
			auto result = utils::numFromString<float>(str);
			if (!result.isOk()) return;
			m_opacity = result.unwrap();
			updateOpacity();
			m_opacitySlider->setValue(std::clamp(m_opacity, 0.0f, 1.0f));
		});
		m_mainLayer->addChild(m_fields->opacityField);

		return true;
	}
	void updateOpacityLabel() {
		if (!precisionParams && !sliderInputs) return SetupOpacityPopup::updateOpacityLabel();
		if (m_opacityLabel == nullptr || m_fields->opacityField == nullptr) return;

		if (!sliderInputs) {
			m_opacityLabel->setString(fmt::format("Opacity: {}", m_opacity).c_str());
			return;
		}
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
	}

	#ifdef GEODE_IS_MACOS
	void sliderChanged(CCObject* sender) {
		SetupOpacityPopup::sliderChanged(sender);

		if ((!precisionParams && !sliderInputs) || sender->getTag() != 2) return;
		if (m_opacityLabel == nullptr) return;

		if (!sliderInputs) {
			m_opacityLabel->setString(fmt::format("Opacity: {}", m_opacity).c_str());
			return;
		}
		if (m_fields->opacityField == nullptr) return;
		m_fields->opacityField->setString(precisionParams ? fmt::format("{}", m_opacity) : fmt::format("{:.2f}", m_opacity));
	}
	#endif

	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return SetupOpacityPopup::textChanged(inputNode);
		if (m_disableTextDelegate) return;

		std::string str = inputNode->getString();

		int type = inputNode->getTag();
		if (type == 3) { //target group ID
			m_groupID = utils::numFromString<int>(str).unwrapOr(0);
			//this function is inlined on some platforms and not in bindings yet
			//updateTargetID();
			updateTriggers(this, [this](EffectGameObject* object) {
				object->setTargetID(m_groupID);
			});
			updateEditorLabel();
		} else { //fade time
			m_fadeTime = utils::numFromString<float>(str).unwrapOr(0);
			updateDuration();
			m_fadeTimeSlider->setValue(float(m_fadeTime / 10.0));
		}
	}
};
#include <Geode/modify/SetupTimeWarpPopup.hpp>
class $modify(PrecisionTimeWarpPopup, SetupTimeWarpPopup) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("SetupTimeWarpPopup::updateTimeWarpLabel", Priority::Late)) {
			log::error("failed to set hook priority for SetupTimeWarpPopup::updateTimeWarpLabel");
		}
	}

	struct Fields {
		CCLabelBMFont* newTimeWarpLabel;
		TextInput* timeWarpField;
	};

	bool init(EffectGameObject* p0, CCArray* p1) {
		if (!SetupTimeWarpPopup::init(p0, p1)) return false;

		if (!sliderInputs) return true;

		m_timeWarpLabel->setOpacity(0);

		m_fields->newTimeWarpLabel = CCLabelBMFont::create("TimeMod: ", "goldFont.fnt");
		m_fields->newTimeWarpLabel->setScale(0.7);
		m_fields->newTimeWarpLabel->setPosition(m_timeWarpLabel->getPosition());
		m_fields->newTimeWarpLabel->setAnchorPoint(ccp(1.0f, 0.5f));
		m_fields->newTimeWarpLabel->setID("time-mod-label"_spr);
		m_mainLayer->addChild(m_fields->newTimeWarpLabel);

		m_fields->timeWarpField = TextInput::create(70, "");
		m_fields->timeWarpField->setID("time-mod-field"_spr);
		m_fields->timeWarpField->setPosition(m_timeWarpLabel->getPositionX() + 40, m_timeWarpLabel->getPositionY());
		m_fields->timeWarpField->setCommonFilter(CommonFilter::Float);
		m_fields->timeWarpField->setString(precisionParams ? fmt::format("{}", m_timeWarpMod) : fmt::format("{:.2f}", m_timeWarpMod));
		m_fields->timeWarpField->setCallback([this](const std::string& str) {
			auto result = utils::numFromString<float>(str);
			if (!result.isOk()) return;
			auto value = result.unwrap();
			m_timeWarpMod = value;
			updateTriggers(this, [value](GameObject* object) {
				((EffectGameObject*) object)->m_timeWarpTimeMod = value;
			});
			m_timeWarpSlider->setValue(std::clamp((value - 0.1f) / 1.9f, 0.0f, 1.0f));
		});
		m_mainLayer->addChild(m_fields->timeWarpField);

		return true;
	};

	#ifdef GEODE_IS_MACOS
	void sliderChanged(CCObject* sender) {
		SetupTimeWarpPopup::sliderChanged(sender);

		if (!precisionParams && !sliderInputs) return;
		if (m_timeWarpLabel == nullptr || m_fields->timeWarpField == nullptr) return;

		if (!sliderInputs) {
			m_timeWarpLabel->setString(fmt::format("Opacity: {}", m_timeWarpMod).c_str());
			return;
		}
		m_fields->timeWarpField->setString(precisionParams ? fmt::format("{}", m_timeWarpMod) : fmt::format("{:.2f}", m_timeWarpMod));
	}
	#endif

	void updateTimeWarpLabel() {
		if (!precisionParams && !sliderInputs) return SetupTimeWarpPopup::updateTimeWarpLabel();
		if (m_timeWarpLabel == nullptr || m_fields->timeWarpField == nullptr) return;

		if (!sliderInputs) {
			m_timeWarpLabel->setString(fmt::format("Opacity: {}", m_timeWarpMod).c_str());
			return;
		}
		m_fields->timeWarpField->setString(precisionParams ? fmt::format("{}", m_timeWarpMod) : fmt::format("{:.2f}", m_timeWarpMod));
	}
};
#include <Geode/modify/SetupRandTriggerPopup.hpp>
class $modify(PrecisionRandTriggerPopup, SetupRandTriggerPopup) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("SetupRandTriggerPopup::textChanged", Priority::Late)) {
			log::error("failed to set hook priority for SetupRandTriggerPopup::textChanged");
		}
	}

	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return SetupRandTriggerPopup::textChanged(inputNode);
		if (m_disableTextDelegate) return;

		std::string str = inputNode->getString();

		int type = inputNode->getTag();
		switch (type) {
			case 3: { //target id 1
				int value = utils::numFromString<int>(str).unwrapOr(0);
				m_groupID1 = value;
				//these also are inlined on some platforms
				//updateTargetID();
				updateTriggers(this, [this](EffectGameObject* object) {
					object->setTargetID(m_groupID1);
				});
				updateEditorLabel();
				break;
			}
			case 5: { //target id 2
				int value = utils::numFromString<int>(str).unwrapOr(0);
				m_groupID2 = value;
				//updateTargetID2();
				updateTriggers(this, [this](EffectGameObject* object) {
					object->setTargetID2(m_groupID2);
				});
				updateEditorLabel();
				break;
			}
			case 4: { //chance
				float value = utils::numFromString<float>(str).unwrapOr(0);
				m_chancePercent = value;
				updateChance();
				break;
			}
			default: break;
		}
	}
};
#include <Geode/modify/ConfigureValuePopup.hpp>
class $modify(PrecisionValuePopup, ConfigureValuePopup) {
	void updateTextInputLabel() {
		if (!precisionParams) return ConfigureValuePopup::updateTextInputLabel();

		bool oldDisableTextDelegate = m_disableTextDelegate;
		m_disableTextDelegate = true;

		if (m_input != nullptr)
			m_input->setString(fmt::format("{}", m_value));

		m_disableTextDelegate = oldDisableTextDelegate;
	}
	void sliderChanged(CCObject* sender) {
		if (!precisionParams) return ConfigureValuePopup::sliderChanged(sender);

		m_enableDelegate = true; //flag that a value has changed and needs to be saved
		float sliderValue = reinterpret_cast<SliderThumb*>(sender)->getValue();
		float value = sliderValue * (m_maximum - m_minimum) + m_minimum;
		//slider value needs to be rounded here instead
		//because it is no longer rounded on save
		value = std::roundf(value * 100.0f) / 100.0f;
		m_value = value;
		updateTextInputLabel();
	}
	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return ConfigureValuePopup::textChanged(inputNode);
		if (m_disableTextDelegate) return;

		m_enableDelegate = true; //flag that a value has changed and needs to be saved
		float value = utils::numFromString<float>(inputNode->getString()).unwrapOr(0);
		float sliderValue = std::clamp((value - m_minimum) / (m_maximum - m_minimum), 0.0f, 1.0f);
		if (m_slider != nullptr)
			m_slider->setValue(sliderValue);
		m_value = value;
	}
};
#include <Geode/modify/ConfigureHSVWidget.hpp>
class $modify(PrecisionHSVWidget, ConfigureHSVWidget) {
	static void onModify(auto& self) {
		if (!self.setHookPriorityPre("ConfigureHSVWidget::init", Priority::Late)) {
			log::error("failed to set hook priority for ConfigureHSVWidget::init");
		}
		if (!self.setHookPriorityPost("ConfigureHSVWidget::updateLabels", Priority::Late)) {
			log::error("failed to set hook priority for ConfigureHSVWidget::updateLabels");
		}
	}
	bool init(ccHSVValue hsv, bool unused, bool addInputs) {
		//honestly not sure why there isn't at least an option to configure this in game
		//the code is already there, but the numeric input fields are specifically disabled
		//on every instance of this widget except on the Edit Object screen
		if (sliderInputs) addInputs = true;

		return ConfigureHSVWidget::init(hsv, unused, addInputs);
	}

	void textChanged(CCTextInputNode* inputNode) override {
		if (!precisionParams) return ConfigureHSVWidget::textChanged(inputNode);
		if (m_updating) return;

		float value = utils::numFromString<float>(inputNode->getString()).unwrapOr(0);
		switch (inputNode->getTag()) {
			case 1:
				m_hsv.h = value;
				break;
			case 2:
				m_hsv.s = value;
				break;
			case 3:
				m_hsv.v = value;
				break;
			default: return ConfigureHSVWidget::textChanged(inputNode);
		}
		//this fixes a segfault executing 0x0 when exiting the color trigger menu for some reason
		//no idea why but it works i guess, i think it's the check for m_selected
		if (!m_hueSlider || !m_saturationSlider || !m_brightnessSlider || !m_bVisible || !inputNode->m_selected) return;
		updateSliders();

		//original textChanged function is missing this
		//since the only place m_addInputs is normally true is for the Edit Object HSV menu,
		//which doesn't have a delegate and instead just reads out the HSV values once when the menu is closed
		if (m_delegate) m_delegate->hsvChanged(this);
	}

	void updateLabels() {
		if (!precisionParams) return ConfigureHSVWidget::updateLabels();

		auto hStr = fmt::format("{}", m_hsv.h);
		auto sStr = fmt::format("{}", m_hsv.s);
		auto vStr = fmt::format("{}", m_hsv.v);

		if (m_addInputs) {
			reinterpret_cast<CCTextInputNode*>(m_inputs->objectForKey(1))->setString(hStr);
			reinterpret_cast<CCTextInputNode*>(m_inputs->objectForKey(2))->setString(sStr);
			reinterpret_cast<CCTextInputNode*>(m_inputs->objectForKey(3))->setString(vStr);
		} else {
			m_hueLabel->setString(hStr.c_str());
			m_saturationLabel->setString(sStr.c_str());
			m_brightnessLabel->setString(vStr.c_str());
		}
	}
};
#include <Geode/modify/HSVLiveOverlay.hpp>
#include <utility>
class $modify(PrecisionHSVOverlay, HSVLiveOverlay) {
	//incredibly hacky workaround to make sure inputs get sent to the text inputs instead of the editor
	class HSVTouchBlocker : public CCLayer {
		ConfigureHSVWidget* m_widget = nullptr;

		bool init(ConfigureHSVWidget* widget) {
			if (!CCLayer::init()) return false;

			m_widget = widget;
			setTouchEnabled(true);
			return true;
		}

	public:
		void registerWithTouchDispatcher() override {
			CCTouchDispatcher::get()->addTargetedDelegate(this, 0, true);
		}
		bool ccTouchBegan(CCTouch* pTouch, CCEvent* pEvent) override {
			if (!m_widget) return false;

			auto touchPos = pTouch->getLocation();
			//log::info("touch at {} {}", touchPos.x, touchPos.y);
			auto keys = m_widget->m_inputs->allKeys();
			unsigned int count = m_widget->m_inputs->count();
			for (unsigned int i = 0; i < count; i++) {
				//log::info("{}", i);
				if (auto input = typeinfo_cast<CCTextInputNode*>(
					m_widget->m_inputs->objectForKey(((CCInteger*) keys->objectAtIndex(i))->getValue()))) {
					auto pos = m_widget->convertToWorldSpace(input->getPosition());
					auto size = m_widget->convertToWorldSpace(input->getPosition() + input->getContentSize()) - pos;
					//log::info("check with {} {}, size {} {}", pos.x, pos.y, size.x, size.y);

					if (abs(touchPos.x - pos.x) < size.x && abs(touchPos.y - pos.y) < size.y) {
						input->onClickTrackNode(true);
						input->updateCursorPosition(touchPos, {pos, size});
						return true;
					}
				}
			}
			return false;
		}
		static HSVTouchBlocker* create(ConfigureHSVWidget* widget) {
			// ReSharper disable once CppDFAMemoryLeak
			auto ret = new HSVTouchBlocker();
			if (ret->init(widget)) {
				ret->autorelease();
				return ret;
			}
			delete ret;
			return nullptr;
		}
	};

	static void onModify(auto& self) {
		if (!self.setHookPriorityPost("HSVLiveOverlay::init", Priority::Late)) {
			log::error("failed to set hook priority for HSVLiveOverlay::init");
		}
	}

	bool init(GameObject* targetObject, CCArray* targetObjects, ccColor3B p2, ccColor3B p3) {
		if (!HSVLiveOverlay::init(targetObject, targetObjects, p2, p3)) return false;
		if (!sliderInputs) return true;

		if (auto newLayer = HSVTouchBlocker::create(m_widget)) {
			newLayer->setID("hsv-touch-blocker"_spr);
			addChild(newLayer);
		}

		auto keys = m_widget->m_inputs->allKeys();
		unsigned int count = keys->count();
		for (unsigned int i = 0; i < count; i++) {
			//log::info("{}", i);
			if (auto input = typeinfo_cast<CCTextInputNode*>(
				m_widget->m_inputs->objectForKey(((CCInteger*) keys->objectAtIndex(i))->getValue()))) {
				//another incredibly hacky workaround, this time to make the text fields accept inputs
				//because they don't normally for some reason i am probably too dumb to understand

				//setting this exact user object to true tricks Geode into thinking this is a geode::TextInput
				//which handles input logic differently and in a more reliable way (i think)
				//there is probably a better way to make this text input field detect clicks but i guess this works
				input->setUserObject("fix-text-input", CCBool::create(true));
			}
		}

		// ReSharper disable once CppDFAMemoryLeak
		return true;
	}
};
void onSmallStepToggle(SetupTriggerPopup* self, CCObject* sender) {
	auto toggle = static_cast<CCMenuItemToggler*>(sender); // NOLINT(*-pro-type-static-cast-downcast)
	areaTriggerSmallStepState = !areaTriggerSmallStepState;

	bool oldDisableTextDelegate = self->m_disableTextDelegate;
	self->m_disableTextDelegate = true;
	self->updateDefaultTriggerValues();
	self->m_disableTextDelegate = oldDisableTextDelegate;
	if (!typeinfo_cast<SetupAreaAnimTriggerPopup*>(self) && !typeinfo_cast<SetupEnterEffectPopup*>(self)) {
		//updateDefaultTriggerValues toggles on all pages at once
		//call goToPage again so that only the current page is visible
		self->goToPage(self->m_page, false);
	}
}
void addSmallStepToggle(SetupTriggerPopup* self, cocos2d::SEL_MenuHandler smallStepToggleCallback) {
	CCSize windowSize = CCDirector::sharedDirector()->getWinSize();
	CCPoint position = {
		windowSize.width * 0.5f - 190.0f,
		(windowSize.height * 0.5f) - (self->m_height * 0.5f) + 44.0f,
	};
	auto smallStepToggle = GameToolbox::createToggleButton(
		"Small\nStep",
		smallStepToggleCallback,
		areaTriggerSmallStepState,
		self->m_buttonMenu,
		position,
		self,
		self->m_mainLayer,
		0.7f, 0.35f, 110.0f, { 8.0f, 0.0f }, "bigFont.fnt", false, 0,
		self->getPageContainer(0));
	smallStepToggle->setID("area_trigger_small_step_toggle"_spr);
}
#include <Geode/modify/SetupAreaMoveTriggerPopup.hpp>
class $modify(PrecisionAreaMoveTriggerPopup, SetupAreaMoveTriggerPopup) {
	void updateInputNode(int tag, float value) override {
		if (!precisionParams || !areaTriggerSmallStepState) return SetupAreaMoveTriggerPopup::updateInputNode(tag, value);

		//bypass division by 3, use small step units instead
		SetupTriggerPopup::updateInputNode(tag, value); // NOLINT(*-parent-virtual-call)
	}
	void updateInputValue(int tag, float& value) override {
		if (!precisionParams || !areaTriggerSmallStepState) return SetupAreaMoveTriggerPopup::updateInputValue(tag, value);

		//bypass multiplication by 3, use small step units instead
		SetupTriggerPopup::updateInputValue(tag, value); // NOLINT(*-parent-virtual-call)
	}

	void smallStepToggleCallback(CCObject* sender) {
		return onSmallStepToggle(this, sender);
	}
	$override
	void addAreaDefaultControls(int objectID) {
		SetupAreaMoveTriggerPopup::addAreaDefaultControls(objectID);
		if (static_cast<int>(areaTriggerSmallStepMode) < 0) return;

		addSmallStepToggle(this, menu_selector(PrecisionAreaMoveTriggerPopup::smallStepToggleCallback));
	}
};
#include <Geode/modify/SetupAreaAnimTriggerPopup.hpp>
class $modify(PrecisionAreaAnimTriggerPopup, SetupAreaAnimTriggerPopup) {
	void smallStepToggleCallback(CCObject* sender) {
		return onSmallStepToggle(this, sender);
	}
	bool init(EnterEffectObject* object, CCArray* objects, int id) {
		if (!SetupAreaAnimTriggerPopup::init(object, objects, id)) return false;
		if (static_cast<int>(areaTriggerSmallStepMode) < 0) return true;

		addSmallStepToggle(this, menu_selector(PrecisionAreaAnimTriggerPopup::smallStepToggleCallback));
		return true;
	}
};
#include <Geode/modify/SetupEnterEffectPopup.hpp>
class $modify(PrecisionEnterEffectPopup, SetupEnterEffectPopup) {
	//on Windows the updateInputNode and updateInputValue functions for SetupEnterEffectPopup point to the same address as SetupAreaMoveTriggerPopup
	//on other platforms they don't, so they need to be hooked again for this class
#ifndef GEODE_IS_WINDOWS
	void updateInputNode(int tag, float value) override {
		if (!precisionParams || !areaTriggerSmallStepState) return SetupEnterEffectPopup::updateInputNode(tag, value);

		//bypass division by 3, use small step units instead
		SetupTriggerPopup::updateInputNode(tag, value); // NOLINT(*-parent-virtual-call)
	}
	void updateInputValue(int tag, float& value) override {
		if (!precisionParams || !areaTriggerSmallStepState) return SetupEnterEffectPopup::updateInputValue(tag, value);

		//bypass multiplication by 3, use small step units instead
		SetupTriggerPopup::updateInputValue(tag, value); // NOLINT(*-parent-virtual-call)
	}
#endif

	void smallStepToggleCallback(CCObject* sender) {
		return onSmallStepToggle(this, sender);
	}
	bool init(EnterEffectObject* object, CCArray* objects, int id) {
		if (!SetupEnterEffectPopup::init(object, objects, id)) return false;
		if (static_cast<int>(areaTriggerSmallStepMode) < 0) return true;

		//i think this is how i need to do this right?
		addSmallStepToggle(this, menu_selector(PrecisionEnterEffectPopup::smallStepToggleCallback));
		return true;
	}
};