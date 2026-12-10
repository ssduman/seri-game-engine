#pragma once

#include "seri/asset/AssetBase.h"
#include "seri/font/Font.h"
#include "seri/graphic/Model.h"
#include "seri/texture/TextureBase.h"

#include <memory>

namespace seri::asset
{
	class AssetLoadTask
	{
	public:
		AssetLoadTask(const AssetMetadata& metadata) : _metadata(metadata)
		{
		}

		virtual ~AssetLoadTask() = default;

		virtual void Decode() = 0;
		virtual std::shared_ptr<AssetBase> Finish() = 0;

		const AssetMetadata& GetMetadata() const
		{
			return _metadata;
		}

		static std::unique_ptr<AssetLoadTask> Create(const AssetMetadata& metadata);

	protected:
		AssetMetadata _metadata{};

	};

	class TextureLoadTask : public AssetLoadTask
	{
	public:
		TextureLoadTask(const AssetMetadata& metadata);

		void Decode() override;
		std::shared_ptr<AssetBase> Finish() override;

	private:
		TextureDesc _desc{};
		void* _image{ nullptr };
		int _width{ 0 };
		int _height{ 0 };
		int _components{ 0 };

	};

	class MeshLoadTask : public AssetLoadTask
	{
	public:
		MeshLoadTask(const AssetMetadata& metadata);

		void Decode() override;
		std::shared_ptr<AssetBase> Finish() override;

	private:
		std::shared_ptr<seri::Model> _model{};

	};

	class FontLoadTask : public AssetLoadTask
	{
	public:
		FontLoadTask(const AssetMetadata& metadata);

		void Decode() override;
		std::shared_ptr<AssetBase> Finish() override;

	private:
		std::shared_ptr<seri::font::Font> _font{};
		bool _decoded{ false };

	};

}
