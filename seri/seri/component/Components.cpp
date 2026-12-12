#include "Seripch.h"

#include "seri/component/Components.h"

namespace seri::component
{
	IDComponent IDComponent::Deserialize(const YAML::Node& node)
	{
		IDComponent component{};
		component.id = YAMLUtil::GetType<uint64_t>(node["ID"]);
		component.parentId = YAMLUtil::GetType<uint64_t>(node["ParentID"]);
		component.name = YAMLUtil::DeepCopyYAMLString(node["Name"]);
		return component;
	}
	YAML::Node IDComponent::Serialize(const IDComponent& component)
	{
		YAML::Node node;
		node["ID"] = component.id;
		node["ParentID"] = component.parentId;
		node["Name"] = component.name;
		return node;
	}

	TransformComponent TransformComponent::Deserialize(const YAML::Node& node)
	{
		TransformComponent component{};
		component.position = YAMLUtil::Vec3FromYAML(node["Position"]);
		component.rotation = YAMLUtil::Vec3FromYAML(node["Rotation"]);
		component.scale = YAMLUtil::Vec3FromYAML(node["Scale"]);

		if (node["IsActive"])
		{
			component.isActive = YAMLUtil::GetType<bool>(node["IsActive"]);
		}

		return component;
	}
	YAML::Node TransformComponent::Serialize(const TransformComponent& component)
	{
		YAML::Node node;
		node["Position"] = YAMLUtil::Vec3ToYAML(component.position);
		node["Rotation"] = YAMLUtil::Vec3ToYAML(component.rotation);
		node["Scale"] = YAMLUtil::Vec3ToYAML(component.scale);
		node["IsActive"] = component.isActive;
		return node;
	}

	SceneComponent SceneComponent::Deserialize(const YAML::Node& node)
	{
		SceneComponent component{};
		component.version = YAMLUtil::DeepCopyYAMLString(node["Version"]);
		component.isActive = YAMLUtil::GetType<bool>(node["IsActive"]);

		if (node["Environment"])
		{
			const YAML::Node& environmentNode = node["Environment"];
			component.backgroundMode = static_cast<seri::util::BackgroundMode>(YAMLUtil::GetType<int>(environmentNode["BackgroundMode"]));
			component.backgroundColor = YAMLUtil::Vec3FromYAML(environmentNode["BackgroundColor"]);
			component.skyboxAssetId = YAMLUtil::GetType<uint64_t>(environmentNode["SkyboxAssetID"]);

			if (environmentNode["AmbientIntensity"])
			{
				component.ambientIntensity = YAMLUtil::GetType<float>(environmentNode["AmbientIntensity"]);
			}
			if (environmentNode["AmbientColor"])
			{
				component.ambientColor = YAMLUtil::Vec3FromYAML(environmentNode["AmbientColor"]);
			}
			if (environmentNode["FogEnabled"])
			{
				component.fogEnabled = YAMLUtil::GetType<bool>(environmentNode["FogEnabled"]);
				component.fogColor = YAMLUtil::Vec3FromYAML(environmentNode["FogColor"]);
				component.fogDensity = YAMLUtil::GetType<float>(environmentNode["FogDensity"]);
			}
			if (environmentNode["Exposure"])
			{
				component.exposure = YAMLUtil::GetType<float>(environmentNode["Exposure"]);
			}
		}

		if (node["PostProcess"])
		{
			const YAML::Node& postNode = node["PostProcess"];
			component.postProcess.fxaaEnabled = YAMLUtil::GetType<bool>(postNode["FxaaEnabled"]);
			component.postProcess.colorAdjustEnabled = YAMLUtil::GetType<bool>(postNode["ColorAdjustEnabled"]);
			component.postProcess.brightness = YAMLUtil::GetType<float>(postNode["Brightness"]);
			component.postProcess.contrast = YAMLUtil::GetType<float>(postNode["Contrast"]);
			component.postProcess.saturation = YAMLUtil::GetType<float>(postNode["Saturation"]);
			component.postProcess.vignetteEnabled = YAMLUtil::GetType<bool>(postNode["VignetteEnabled"]);
			component.postProcess.vignetteIntensity = YAMLUtil::GetType<float>(postNode["VignetteIntensity"]);
			component.postProcess.vignetteSmoothness = YAMLUtil::GetType<float>(postNode["VignetteSmoothness"]);
			component.postProcess.vignetteColor = YAMLUtil::Vec3FromYAML(postNode["VignetteColor"]);
		}

		return component;
	}
	YAML::Node SceneComponent::Serialize(const SceneComponent& component)
	{
		YAML::Node environmentNode;
		environmentNode["BackgroundMode"] = static_cast<int>(component.backgroundMode);
		environmentNode["BackgroundColor"] = YAMLUtil::Vec3ToYAML(component.backgroundColor);
		environmentNode["SkyboxAssetID"] = component.skyboxAssetId;
		environmentNode["AmbientIntensity"] = component.ambientIntensity;
		environmentNode["AmbientColor"] = YAMLUtil::Vec3ToYAML(component.ambientColor);
		environmentNode["FogEnabled"] = component.fogEnabled;
		environmentNode["FogColor"] = YAMLUtil::Vec3ToYAML(component.fogColor);
		environmentNode["FogDensity"] = component.fogDensity;
		environmentNode["Exposure"] = component.exposure;

		YAML::Node postNode;
		postNode["FxaaEnabled"] = component.postProcess.fxaaEnabled;
		postNode["ColorAdjustEnabled"] = component.postProcess.colorAdjustEnabled;
		postNode["Brightness"] = component.postProcess.brightness;
		postNode["Contrast"] = component.postProcess.contrast;
		postNode["Saturation"] = component.postProcess.saturation;
		postNode["VignetteEnabled"] = component.postProcess.vignetteEnabled;
		postNode["VignetteIntensity"] = component.postProcess.vignetteIntensity;
		postNode["VignetteSmoothness"] = component.postProcess.vignetteSmoothness;
		postNode["VignetteColor"] = YAMLUtil::Vec3ToYAML(component.postProcess.vignetteColor);

		YAML::Node node;
		node["Version"] = component.version;
		node["IsActive"] = component.isActive;
		node["Environment"] = environmentNode;
		node["PostProcess"] = postNode;
		return node;
	}

	MeshComponent MeshComponent::Deserialize(const YAML::Node& node)
	{
		MeshComponent component{};
		component.meshAssetId = YAMLUtil::GetType<uint64_t>(node["MeshAssetID"]);
		return component;
	}
	YAML::Node MeshComponent::Serialize(const MeshComponent& component)
	{
		YAML::Node node;
		node["MeshAssetID"] = component.meshAssetId;
		return node;
	}

	MeshRendererComponent MeshRendererComponent::Deserialize(const YAML::Node& node)
	{
		MeshRendererComponent component{};

		const YAML::Node& materialsNode = node["MaterialAssetIDs"];
		if (materialsNode && materialsNode.IsSequence())
		{
			for (const auto& materialNode : materialsNode)
			{
				component.materialAssetIds.emplace_back(YAMLUtil::GetType<uint64_t>(materialNode));
			}
		}
		else if (node["MaterialAssetID"])
		{
			component.materialAssetIds.emplace_back(YAMLUtil::GetType<uint64_t>(node["MaterialAssetID"]));
		}

		component.castShadow = YAMLUtil::GetType<bool>(node["CastShadow"]);

		return component;
	}
	YAML::Node MeshRendererComponent::Serialize(const MeshRendererComponent& component)
	{
		YAML::Node materialsNode;
		for (uint64_t materialAssetId : component.materialAssetIds)
		{
			materialsNode.push_back(materialAssetId);
		}

		YAML::Node node;
		node["MaterialAssetIDs"] = materialsNode;
		node["CastShadow"] = component.castShadow;
		return node;
	}

	SkinnedMeshRendererComponent SkinnedMeshRendererComponent::Deserialize(const YAML::Node& node)
	{
		SkinnedMeshRendererComponent component{};
		component.meshAssetId = YAMLUtil::GetType<uint64_t>(node["MeshAssetID"]);

		const YAML::Node& materialsNode = node["MaterialAssetIDs"];
		if (materialsNode && materialsNode.IsSequence())
		{
			for (const auto& materialNode : materialsNode)
			{
				component.materialAssetIds.emplace_back(YAMLUtil::GetType<uint64_t>(materialNode));
			}
		}

		if (node["CastShadow"])
		{
			component.castShadow = YAMLUtil::GetType<bool>(node["CastShadow"]);
		}

		return component;
	}
	YAML::Node SkinnedMeshRendererComponent::Serialize(const SkinnedMeshRendererComponent& component)
	{
		YAML::Node materialsNode;
		for (uint64_t materialAssetId : component.materialAssetIds)
		{
			materialsNode.push_back(materialAssetId);
		}

		YAML::Node node;
		node["MeshAssetID"] = component.meshAssetId;
		node["MaterialAssetIDs"] = materialsNode;
		node["CastShadow"] = component.castShadow;
		return node;
	}

	CanvasComponent CanvasComponent::Deserialize(const YAML::Node& node)
	{
		CanvasComponent component{};
		component.mode = static_cast<seri::ui::CanvasRenderMode>(YAMLUtil::GetType<int>(node["Mode"]));
		component.sortOrder = YAMLUtil::GetType<int>(node["SortOrder"]);
		return component;
	}
	YAML::Node CanvasComponent::Serialize(const CanvasComponent& component)
	{
		YAML::Node node;
		node["Mode"] = static_cast<int>(component.mode);
		node["SortOrder"] = component.sortOrder;
		return node;
	}

	RectComponent RectComponent::Deserialize(const YAML::Node& node)
	{
		RectComponent component{};
		component.anchorMin = YAMLUtil::Vec2FromYAML(node["AnchorMin"]);
		component.anchorMax = YAMLUtil::Vec2FromYAML(node["AnchorMax"]);
		component.pivot = YAMLUtil::Vec2FromYAML(node["Pivot"]);
		component.anchoredPosition = YAMLUtil::Vec2FromYAML(node["AnchoredPosition"]);
		component.sizeDelta = YAMLUtil::Vec2FromYAML(node["SizeDelta"]);
		return component;
	}
	YAML::Node RectComponent::Serialize(const RectComponent& component)
	{
		YAML::Node node;
		node["AnchorMin"] = YAMLUtil::Vec2ToYAML(component.anchorMin);
		node["AnchorMax"] = YAMLUtil::Vec2ToYAML(component.anchorMax);
		node["Pivot"] = YAMLUtil::Vec2ToYAML(component.pivot);
		node["AnchoredPosition"] = YAMLUtil::Vec2ToYAML(component.anchoredPosition);
		node["SizeDelta"] = YAMLUtil::Vec2ToYAML(component.sizeDelta);
		return node;
	}

	ButtonComponent ButtonComponent::Deserialize(const YAML::Node& node)
	{
		ButtonComponent component{};
		component.interactable = YAMLUtil::GetType<bool>(node["Interactable"]);
		component.normalColor = YAMLUtil::Vec4FromYAML(node["NormalColor"]);
		component.hoverColor = YAMLUtil::Vec4FromYAML(node["HoverColor"]);
		component.pressedColor = YAMLUtil::Vec4FromYAML(node["PressedColor"]);
		component.disabledColor = YAMLUtil::Vec4FromYAML(node["DisabledColor"]);
		return component;
	}
	YAML::Node ButtonComponent::Serialize(const ButtonComponent& component)
	{
		YAML::Node node;
		node["Interactable"] = component.interactable;
		node["NormalColor"] = YAMLUtil::Vec4ToYAML(component.normalColor);
		node["HoverColor"] = YAMLUtil::Vec4ToYAML(component.hoverColor);
		node["PressedColor"] = YAMLUtil::Vec4ToYAML(component.pressedColor);
		node["DisabledColor"] = YAMLUtil::Vec4ToYAML(component.disabledColor);
		return node;
	}

	SpriteRendererComponent SpriteRendererComponent::Deserialize(const YAML::Node& node)
	{
		SpriteRendererComponent component{};
		component.textureAssetId = YAMLUtil::GetType<uint64_t>(node["TextureAssetID"]);
		component.color = YAMLUtil::Vec4FromYAML(node["Color"]);
		component.flipX = YAMLUtil::GetType<bool>(node["FlipX"]);
		component.flipY = YAMLUtil::GetType<bool>(node["FlipY"]);
		return component;
	}
	YAML::Node SpriteRendererComponent::Serialize(const SpriteRendererComponent& component)
	{
		YAML::Node node;
		node["TextureAssetID"] = component.textureAssetId;
		node["Color"] = YAMLUtil::Vec4ToYAML(component.color);
		node["FlipX"] = component.flipX;
		node["FlipY"] = component.flipY;
		return node;
	}

	AnimatorComponent AnimatorComponent::Deserialize(const YAML::Node& node)
	{
		AnimatorComponent component{};
		component.playing = YAMLUtil::GetType<bool>(node["Playing"]);
		component.loop = YAMLUtil::GetType<bool>(node["Loop"]);
		component.speed = YAMLUtil::GetType<float>(node["Speed"]);
		if (node["FadeDuration"])
		{
			component.fadeDuration = YAMLUtil::GetType<float>(node["FadeDuration"]);
		}
		if (node["ClipAssetID"])
		{
			component.clipAssetId = YAMLUtil::GetType<uint64_t>(node["ClipAssetID"]);
		}
		if (node["ClipIndex"])
		{
			component.clipIndex = YAMLUtil::GetType<int>(node["ClipIndex"]);
		}
		if (node["ASMAssetID"])
		{
			component.asmAssetId = YAMLUtil::GetType<uint64_t>(node["ASMAssetID"]);
		}
		if (node["Mode"])
		{
			component.mode = static_cast<seri::animation::AnimatorMode>(YAMLUtil::GetType<int>(node["Mode"]));
		}
		else if (component.asmAssetId != 0)
		{
			component.mode = seri::animation::AnimatorMode::animation_state_machine;
		}
		return component;
	}
	YAML::Node AnimatorComponent::Serialize(const AnimatorComponent& component)
	{
		YAML::Node node;
		node["Mode"] = static_cast<int>(component.mode);
		node["Playing"] = component.playing;
		node["Loop"] = component.loop;
		node["Speed"] = component.speed;
		node["FadeDuration"] = component.fadeDuration;
		node["ClipAssetID"] = component.clipAssetId;
		node["ClipIndex"] = component.clipIndex;
		node["ASMAssetID"] = component.asmAssetId;
		return node;
	}

	CameraComponent CameraComponent::Deserialize(const YAML::Node& node)
	{
		CameraComponent component{};
		component.isMain = YAMLUtil::GetType<bool>(node["IsMain"]);
		component.isOrtho = YAMLUtil::GetType<bool>(node["IsOrtho"]);
		component.fov = YAMLUtil::GetType<float>(node["FoV"]);
		component.orthoSize = YAMLUtil::GetType<float>(node["OrthoSize"]);
		component.nearPlane = YAMLUtil::GetType<float>(node["NearPlane"]);
		component.farPlane = YAMLUtil::GetType<float>(node["FarPlane"]);
		return component;
	}
	YAML::Node CameraComponent::Serialize(const CameraComponent& component)
	{
		YAML::Node node;
		node["IsMain"] = component.isMain;
		node["IsOrtho"] = component.isOrtho;
		node["FoV"] = component.fov;
		node["OrthoSize"] = component.orthoSize;
		node["NearPlane"] = component.nearPlane;
		node["FarPlane"] = component.farPlane;
		return node;
	}

	DirectionalLightComponent DirectionalLightComponent::Deserialize(const YAML::Node& node)
	{
		DirectionalLightComponent component{};
		component.intensity = YAMLUtil::GetType<float>(node["Intensity"]);
		component.color = YAMLUtil::Vec3FromYAML(node["Color"]);
		return component;
	}
	YAML::Node DirectionalLightComponent::Serialize(const DirectionalLightComponent& component)
	{
		YAML::Node node;
		node["Intensity"] = component.intensity;
		node["Color"] = YAMLUtil::Vec3ToYAML(component.color);
		return node;
	}

	SpotLightComponent SpotLightComponent::Deserialize(const YAML::Node& node)
	{
		SpotLightComponent component{};
		if (node["Range"])
		{
			component.range = YAMLUtil::GetType<float>(node["Range"]);
		}
		component.intensity = YAMLUtil::GetType<float>(node["Intensity"]);
		component.innerAngle = YAMLUtil::GetType<float>(node["InnerAngle"]);
		component.outerAngle = YAMLUtil::GetType<float>(node["OuterAngle"]);
		component.castShadow = YAMLUtil::GetType<bool>(node["CastShadow"]);
		component.color = YAMLUtil::Vec3FromYAML(node["Color"]);
		return component;
	}
	YAML::Node SpotLightComponent::Serialize(const SpotLightComponent& component)
	{
		YAML::Node node;
		node["Range"] = component.range;
		node["Intensity"] = component.intensity;
		node["InnerAngle"] = component.innerAngle;
		node["OuterAngle"] = component.outerAngle;
		node["CastShadow"] = component.castShadow;
		node["Color"] = YAMLUtil::Vec3ToYAML(component.color);
		return node;
	}

	PointLightComponent PointLightComponent::Deserialize(const YAML::Node& node)
	{
		PointLightComponent component{};
		component.range = YAMLUtil::GetType<float>(node["Range"]);
		component.intensity = YAMLUtil::GetType<float>(node["Intensity"]);
		component.color = YAMLUtil::Vec3FromYAML(node["Color"]);
		if (node["CastShadow"])
		{
			component.castShadow = YAMLUtil::GetType<bool>(node["CastShadow"]);
		}
		return component;
	}
	YAML::Node PointLightComponent::Serialize(const PointLightComponent& component)
	{
		YAML::Node node;
		node["Range"] = component.range;
		node["Intensity"] = component.intensity;
		node["CastShadow"] = component.castShadow;
		node["Color"] = YAMLUtil::Vec3ToYAML(component.color);
		return node;
	}

	TextComponent TextComponent::Deserialize(const YAML::Node& node)
	{
		TextComponent component{};
		component.fontAssetId = YAMLUtil::GetType<uint64_t>(node["FontAssetID"]);
		component.text = YAMLUtil::DeepCopyYAMLString(node["Text"]);
		component.fontSize = YAMLUtil::GetType<float>(node["FontSize"]);
		component.lineSpacing = YAMLUtil::GetType<float>(node["LineSpacing"]);
		component.color = YAMLUtil::Vec4FromYAML(node["Color"]);
		component.alignH = static_cast<seri::font::TextAlignH>(YAMLUtil::GetType<int>(node["AlignH"]));
		component.alignV = static_cast<seri::font::TextAlignV>(YAMLUtil::GetType<int>(node["AlignV"]));
		return component;
	}
	YAML::Node TextComponent::Serialize(const TextComponent& component)
	{
		YAML::Node node;
		node["FontAssetID"] = component.fontAssetId;
		node["Text"] = component.text;
		node["FontSize"] = component.fontSize;
		node["LineSpacing"] = component.lineSpacing;
		node["Color"] = YAMLUtil::Vec4ToYAML(component.color);
		node["AlignH"] = static_cast<int>(component.alignH);
		node["AlignV"] = static_cast<int>(component.alignV);
		return node;
	}

	AudioComponent AudioComponent::Deserialize(const YAML::Node& node)
	{
		AudioComponent component{};
		component.soundAssetId = YAMLUtil::GetType<uint64_t>(node["SoundAssetID"]);
		component.volume = YAMLUtil::GetType<float>(node["Volume"]);
		component.loop = YAMLUtil::GetType<bool>(node["Loop"]);
		component.playOnStart = YAMLUtil::GetType<bool>(node["PlayOnStart"]);
		return component;
	}
	YAML::Node AudioComponent::Serialize(const AudioComponent& component)
	{
		YAML::Node node;
		node["SoundAssetID"] = component.soundAssetId;
		node["Volume"] = component.volume;
		node["Loop"] = component.loop;
		node["PlayOnStart"] = component.playOnStart;
		return node;
	}

	RigidbodyComponent RigidbodyComponent::Deserialize(const YAML::Node& node)
	{
		RigidbodyComponent component{};
		component.mass = YAMLUtil::GetType<float>(node["Mass"]);
		component.linearDamping = YAMLUtil::GetType<float>(node["LinearDamping"]);
		component.angularDamping = YAMLUtil::GetType<float>(node["AngularDamping"]);
		component.gravityScale = YAMLUtil::GetType<float>(node["GravityScale"]);
		component.isKinematic = YAMLUtil::GetType<bool>(node["IsKinematic"]);
		component.lockPosition = glm::bvec3(YAMLUtil::IVec3FromYAML(node["LockPosition"]));
		component.lockRotation = glm::bvec3(YAMLUtil::IVec3FromYAML(node["LockRotation"]));
		return component;
	}
	YAML::Node RigidbodyComponent::Serialize(const RigidbodyComponent& component)
	{
		YAML::Node node;
		node["Mass"] = component.mass;
		node["LinearDamping"] = component.linearDamping;
		node["AngularDamping"] = component.angularDamping;
		node["GravityScale"] = component.gravityScale;
		node["IsKinematic"] = component.isKinematic;
		node["LockPosition"] = YAMLUtil::IVec3ToYAML(glm::ivec3(component.lockPosition));
		node["LockRotation"] = YAMLUtil::IVec3ToYAML(glm::ivec3(component.lockRotation));
		return node;
	}

	ColliderComponent ColliderComponent::Deserialize(const YAML::Node& node)
	{
		ColliderComponent component{};
		component.shape = static_cast<seri::physics::ColliderShape>(YAMLUtil::GetType<int>(node["Shape"]));
		component.center = YAMLUtil::Vec3FromYAML(node["Center"]);
		component.size = YAMLUtil::Vec3FromYAML(node["Size"]);
		component.radius = YAMLUtil::GetType<float>(node["Radius"]);
		component.height = YAMLUtil::GetType<float>(node["Height"]);
		component.friction = YAMLUtil::GetType<float>(node["Friction"]);
		component.restitution = YAMLUtil::GetType<float>(node["Restitution"]);
		component.isTrigger = YAMLUtil::GetType<bool>(node["IsTrigger"]);
		return component;
	}
	YAML::Node ColliderComponent::Serialize(const ColliderComponent& component)
	{
		YAML::Node node;
		node["Shape"] = static_cast<int>(component.shape);
		node["Center"] = YAMLUtil::Vec3ToYAML(component.center);
		node["Size"] = YAMLUtil::Vec3ToYAML(component.size);
		node["Radius"] = component.radius;
		node["Height"] = component.height;
		node["Friction"] = component.friction;
		node["Restitution"] = component.restitution;
		node["IsTrigger"] = component.isTrigger;
		return node;
	}

	ScriptComponent ScriptComponent::Deserialize(const YAML::Node& node)
	{
		ScriptComponent component{};

		const YAML::Node& scriptsNode = node["Scripts"];
		if (scriptsNode && scriptsNode.IsSequence())
		{
			for (const auto& scriptNode : scriptsNode)
			{
				ScriptComponent::Entry entry{};

				if (scriptNode["Name"])
				{
					entry.name = YAMLUtil::DeepCopyYAMLString(scriptNode["Name"]);
				}
				if (scriptNode["Enabled"])
				{
					entry.enabled = YAMLUtil::GetType<bool>(scriptNode["Enabled"]);
				}
				if (scriptNode["Fields"] && scriptNode["Fields"].IsMap())
				{
					entry.fields = YAML::Clone(scriptNode["Fields"]);
				}

				component.entries.emplace_back(std::move(entry));
			}
		}

		return component;
	}
	YAML::Node ScriptComponent::Serialize(const ScriptComponent& component)
	{
		YAML::Node scriptsNode;
		for (const auto& entry : component.entries)
		{
			YAML::Node scriptNode;
			scriptNode["Name"] = entry.name;
			scriptNode["Enabled"] = entry.enabled;
			if (entry.fields.IsMap() && entry.fields.size() > 0)
			{
				scriptNode["Fields"] = entry.fields;
			}
			scriptsNode.push_back(scriptNode);
		}

		YAML::Node node;
		node["Scripts"] = scriptsNode;
		return node;
	}

}
