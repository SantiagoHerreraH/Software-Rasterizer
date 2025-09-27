#include "Texture.h"
#include "Vector2.h"
#include <iostream>
#include <cassert>
#include <SDL_image.h>

namespace dae
{
	Texture::Texture(SDL_Surface* pSurface) :
		m_pSurface{ pSurface },
		m_pSurfacePixels{ (uint32_t*)pSurface->pixels }
	{
	}

	Texture::~Texture()
	{
		if (m_pSurface)
		{
			SDL_FreeSurface(m_pSurface);
			m_pSurface = nullptr;
		}
	}

	Texture* Texture::LoadFromFile(const std::string& path)
	{
		// Load SDL_Surface using IMG_Load
		SDL_Surface* loadedSurface = IMG_Load(path.c_str());
		if (!loadedSurface) {
			std::cerr << "Error: Unable to load texture from file: " << path
				<< " SDL Error: " << IMG_GetError() << std::endl;
			return nullptr;
		}

		// Create a new Texture object
		Texture* texture = new Texture(loadedSurface);

		return texture;
	}

	ColorRGB Texture::Sample(const Vector2& uv) const
	{
		// Ensure we have a valid surface
		assert(m_pSurface && "Attempted to sample from an invalid surface");

		// Map UV coordinates (0-1) to pixel coordinates on the surface
		int width  = m_pSurface->w;
		int height = m_pSurface->h;

		// Wrap or clamp UV coordinates
		float u = uv.x - std::floor(uv.x);
		float v = uv.y - std::floor(uv.y);

		// Convert UV to pixel indices
		int x = static_cast<int>(u * width);
		int y = static_cast<int>(v * height);

		// Access the pixel data
		uint32_t* pixels = (uint32_t*)m_pSurface->pixels;
		uint32_t pixelColor = pixels[y * width + x];

		// Extract color channels based on pixel format
		SDL_PixelFormat* format = m_pSurface->format;
		
		Uint8 r{};
		Uint8 g{};
		Uint8 b{};
		SDL_GetRGB(pixelColor, format, &r, &g, &b);
		ColorRGB color{ 
			r / (float)255, 
			g / (float)255, 
			b / (float)255 };

		return color;
	}

	Vector3 Texture::SampleNormal(const Vector2& uv) const
	{
		ColorRGB color{ Sample(uv) };
		return Vector3{color.r, color.g, color.b};
	}
}