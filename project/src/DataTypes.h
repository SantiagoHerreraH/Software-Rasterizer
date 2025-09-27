#pragma once
#include "Maths.h"
#include "vector"
#include "Texture.h"

namespace dae
{
	struct Vertex
	{
		Vector3 position{};
		ColorRGB color{colors::White};
		Vector2 uv{}; //W2
		Vector3 normal{}; //W4
		Vector3 tangent{}; //W4
		Vector3 viewDirection{}; //W4
		
	};

	struct Vertex_Out
	{
		Vector4 position{};
		ColorRGB color{ colors::White };
		Vector2 uv{};
		Vector3 normal{};
		Vector3 tangent{};
		Vector3 viewDirection{};
	};

	enum class PrimitiveTopology
	{
		TriangleList,
		TriangleStrip
	};

	struct Material {

		Texture* DiffuseTexture{ nullptr };
		Texture* NormalTexture{ nullptr };

		Texture* SpecularTexture{ nullptr };
		float DefaultSpecular{ 7.f };

		Texture* GlossTexture{ nullptr };
		float DefaultPhongExponent{ 1.f };
		float Shininess{ 25.f };
	};

	struct Transform {
		Vector3 Location;
		Vector3 Rotation{};
		Vector3 Scale{1, 1, 1};
	};

	struct Mesh
	{
		std::vector<Vertex> vertices{};
		std::vector<uint32_t> indices{};
		PrimitiveTopology primitiveTopology{ PrimitiveTopology::TriangleStrip };

		std::vector<Vertex_Out> vertices_out{};
		Matrix worldMatrix{};

		Transform worldTransform{};
		Material material;//could be index, but not necessary for now
	};

	struct ObjectData {
		std::string ObjectName;  // without .obj
		bool HasDiffuseTexture;
		bool HasGlossTexture;
		bool HasNormalTexture;
		bool HasSpecularTexture;
		Transform StartingTransform;
	};

	struct DirectionalLight {
		Vector3 Direction;
		float Intensity{ 7.f };
	};

	//order and numbering matters, do not write things after max and don't assign int values to each render mode
	enum class RenderMode {
		Combined,
		ObservedArea,
		Specular,
		Diffused,
		MAX
	};

	struct KeyState {
		SDL_Scancode Key{};
		bool IsPressed{};
	};
	
}
