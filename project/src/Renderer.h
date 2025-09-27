#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>

#include "Camera.h"
#include "DataTypes.h"

struct SDL_Window;
struct SDL_Surface;

namespace dae
{
	class Texture;
	struct Mesh;
	struct Vertex_Out;
	struct Vertex;
	class Timer;
	class Scene;

	


	class Renderer final
	{

	private:

		const ColorRGB m_Ambient{ 0.03f, 0.03f, 0.03f };

		const float m_CameraStartingNear{ 1.f };
		const float m_CameraStartingFar{ 100.f };

		const Vector3 m_CameraStartingPos{ 0.f, 5.f, -64.f };
		const float m_CameraStartingFOV{ 45.f };

		const float m_RadiansPerSecondForYRotation{ 1.f };

		std::vector<ObjectData> m_ObjectData{
			ObjectData{"vehicle", true, true, true, true,
			Transform{
				Vector3{0.f, 0.f, 0.f} , // location
				Vector3{0.f, 0.f, 0.f} ,  // rotation
				Vector3{1.f, 1.f, 1.f} }  // scale
			}
		};


		std::vector<DirectionalLight> m_Lights{

			DirectionalLight{ Vector3{-0.577f, -0.577f, .577f }}

		};

	public:
		Renderer(SDL_Window* pWindow);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) noexcept = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) noexcept = delete;

		void Update(Timer* pTimer);
		void Render();

		bool SaveBufferToImage() const;

	private:

		void VertexTransformationFunction(Mesh& mesh) const;
		void CopyVertexDataToVertexOut(Mesh& mesh) const;
		ColorRGB PixelShading(const Vertex_Out& vertex, const DirectionalLight& incomingLight, const Vector3& incomingViewDirection, const ColorRGB& ambient, float lambertCosine, float specularReflectance, float phongExponent)const;
		bool WasKeyPressedThisFrame(const uint8_t* pKeyboardState, KeyState& keyState);//no


		SDL_Window* m_pWindow{};

		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};

		float* m_pDepthBufferPixels{};

		Camera m_Camera{};

		KeyState m_ToggleDepth{ SDL_SCANCODE_F4, false};
		KeyState m_ToggleRotation{ SDL_SCANCODE_F5 , false};
		KeyState m_ToggleNormalMap{ SDL_SCANCODE_F6 , false};
		KeyState m_SwitchRenderMode{ SDL_SCANCODE_F7 , false};

		bool m_ShowDepth{ false };
		bool m_ShowNormalMap{ false };
		bool m_RotateObjects{ true };

		RenderMode m_RenderMode{};

		std::unordered_map<std::string, Texture*> m_FileName_To_TexturePtr;
		std::vector<Mesh> m_Meshes;

		int m_Width{};
		int m_Height{};
	};
}
