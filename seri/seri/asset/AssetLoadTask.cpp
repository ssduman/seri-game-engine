#include "Seripch.h"

#include "seri/asset/AssetLoadTask.h"
#include "seri/asset/Assets.h"

namespace seri::asset
{
	std::unique_ptr<AssetLoadTask> AssetLoadTask::Create(const AssetMetadata& metadata)
	{
		switch (metadata.type)
		{
			case AssetType::texture: return std::make_unique<TextureLoadTask>(metadata);
			case AssetType::mesh: return std::make_unique<MeshLoadTask>(metadata);
			case AssetType::font: return std::make_unique<FontLoadTask>(metadata);
			default: return nullptr;
		}
	}

	TextureLoadTask::TextureLoadTask(const AssetMetadata& metadata) : AssetLoadTask(metadata)
	{
		_desc.wrapS = seri::TextureWrap::repeat;
		_desc.wrapT = seri::TextureWrap::repeat;
		_desc.minFilter = seri::TextureMinFilter::linear_mipmap_linear;
		_desc.anisotropy = 16.0f;
	}

	void TextureLoadTask::Decode()
	{
		_image = seri::TextureBase::LoadTexture(_metadata.source.string(), _width, _height, _components, _desc.flip);
	}

	std::shared_ptr<AssetBase> TextureLoadTask::Finish()
	{
		std::shared_ptr<seri::TextureBase> texture = seri::TextureBase::Create();
		texture->Init(_desc, _image, _width, _height, _components);

		return texture;
	}

	MeshLoadTask::MeshLoadTask(const AssetMetadata& metadata) : AssetLoadTask(metadata)
	{
	}

	void MeshLoadTask::Decode()
	{
		YAML::Node root{};
		if (std::filesystem::exists(_metadata.meta))
		{
			root = YAML::LoadFile(_metadata.meta.string());
		}

		_model = MeshAsset::Deserialize(root["Model"], _metadata);
	}

	std::shared_ptr<AssetBase> MeshLoadTask::Finish()
	{
		if (_model)
		{
			_model->Build();
		}

		return _model;
	}

	FontLoadTask::FontLoadTask(const AssetMetadata& metadata) : AssetLoadTask(metadata)
	{
		_font = std::make_shared<seri::font::Font>();
	}

	void FontLoadTask::Decode()
	{
		_decoded = _font->Decode(_metadata.source.string(), seri::font::FontDesc{});
	}

	std::shared_ptr<AssetBase> FontLoadTask::Finish()
	{
		if (!_decoded)
		{
			return nullptr;
		}

		_font->Build();

		return _font;
	}
}
