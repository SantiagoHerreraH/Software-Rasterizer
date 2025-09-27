//External includes
#include "SDL.h"
#include "SDL_surface.h"

//Project includes
#include "Renderer.h"
#include "Maths.h"
#include "Texture.h"
#include "Utils.h"
#include "BRDF.h"

using namespace dae;

Renderer::Renderer(SDL_Window* pWindow) :
	m_pWindow(pWindow)
{
	//Initialize
	SDL_GetWindowSize(pWindow, &m_Width, &m_Height);

	//Create Buffers
	m_pFrontBuffer = SDL_GetWindowSurface(pWindow);
	m_pBackBuffer = SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
	m_pBackBufferPixels = (uint32_t*)m_pBackBuffer->pixels;

	int size = m_Width * m_Height;
	m_pDepthBufferPixels = new float[size];

	for (size_t i = 0; i < size; i++)
	{
		m_pDepthBufferPixels[i] = INFINITY;
	}

	//Initialize Camera
	m_Camera.Initialize(m_CameraStartingFOV, m_CameraStartingPos);
	m_Camera.farClippingDistance = m_CameraStartingFar;
	m_Camera.nearClippingDistance = m_CameraStartingNear;
	m_Camera.CalculateProjectionMatrix(m_Width/(float)m_Height);

	m_Meshes.resize(m_ObjectData.size());

	Texture* currentTexture{ nullptr };

	std::string currentFileName{};
	
	for (size_t i = 0; i < m_ObjectData.size(); i++)
	{
		m_Meshes[i].primitiveTopology = PrimitiveTopology::TriangleList;

		m_Meshes[i].worldTransform = m_ObjectData[i].StartingTransform;

		Utils::ParseOBJ("resources/" + m_ObjectData[i].ObjectName + ".obj", m_Meshes[i].vertices, m_Meshes[i].indices);

		if (m_ObjectData[i].HasDiffuseTexture)
		{
			currentFileName = "resources/" + m_ObjectData[i].ObjectName + "_diffuse.png";

			if (!m_FileName_To_TexturePtr.contains(currentFileName))
			{
				currentTexture = Texture::LoadFromFile(currentFileName);

				if (currentTexture)
				{
					m_FileName_To_TexturePtr.emplace(currentFileName, currentTexture);
					m_Meshes[i].material.DiffuseTexture = currentTexture;
				}
			}
			else
			{
				m_Meshes[i].material.DiffuseTexture = m_FileName_To_TexturePtr.at(currentFileName);
			}
			
		}
		if (m_ObjectData[i].HasGlossTexture)
		{
			currentFileName = "resources/" + m_ObjectData[i].ObjectName + "_gloss.png";

			if (!m_FileName_To_TexturePtr.contains(currentFileName))
			{
				currentTexture = Texture::LoadFromFile(currentFileName);

				if (currentTexture)
				{
					m_FileName_To_TexturePtr.emplace(currentFileName, currentTexture);
					m_Meshes[i].material.GlossTexture = currentTexture;
				}
			}
			else
			{
				m_Meshes[i].material.GlossTexture = m_FileName_To_TexturePtr.at(currentFileName);
			}
		}
		if (m_ObjectData[i].HasNormalTexture)
		{
			currentFileName = "resources/" + m_ObjectData[i].ObjectName + "_normal.png";

			if (!m_FileName_To_TexturePtr.contains(currentFileName))
			{
				currentTexture = Texture::LoadFromFile(currentFileName);

				if (currentTexture)
				{
					m_FileName_To_TexturePtr.emplace(currentFileName, currentTexture);
					m_Meshes[i].material.NormalTexture = currentTexture;
				}
			}
			else
			{
				m_Meshes[i].material.NormalTexture = m_FileName_To_TexturePtr.at(currentFileName);
			}
		}
		if (m_ObjectData[i].HasSpecularTexture)
		{

			currentFileName = "resources/" + m_ObjectData[i].ObjectName + "_specular.png";

			if (!m_FileName_To_TexturePtr.contains(currentFileName))
			{
				currentTexture = Texture::LoadFromFile(currentFileName);

				if (currentTexture)
				{
					m_FileName_To_TexturePtr.emplace(currentFileName, currentTexture);
					m_Meshes[i].material.SpecularTexture = currentTexture;
				}
			}
			else
			{
				m_Meshes[i].material.SpecularTexture = m_FileName_To_TexturePtr.at(currentFileName);
			}
		}
	}
	
	//apply transform to meshes
	for (size_t i = 0; i < m_Meshes.size(); i++)
	{
		m_Meshes[i].worldMatrix =
			Matrix::CreateScale(m_Meshes[i].worldTransform.Scale) *
			Matrix::CreateRotation(m_Meshes[i].worldTransform.Rotation) *
			Matrix::CreateTranslation(m_Meshes[i].worldTransform.Location);
	}

	//copy uv and color data from vertex to vertexOut
	for (size_t i = 0; i < m_Meshes.size(); i++)
	{
		CopyVertexDataToVertexOut(m_Meshes[i]);
	}

	for (size_t i = 0; i < m_Lights.size(); i++)
	{
		m_Lights[i].Direction.Normalize();
	}
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;

	for (auto It = m_FileName_To_TexturePtr.begin(); It != m_FileName_To_TexturePtr.end(); It++)
	{
		delete It->second;
	}
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);

	//Keyboard Input
	const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);


	if (WasKeyPressedThisFrame(pKeyboardState, m_SwitchRenderMode))
	{
		const int renderModeAsInt{int(m_RenderMode)};
		const int renderModeSize{int(RenderMode::MAX)};

		m_RenderMode = RenderMode((renderModeAsInt + 1) % renderModeSize);
	}
	if (WasKeyPressedThisFrame(pKeyboardState, m_ToggleDepth))
	{
		m_ShowDepth = !m_ShowDepth;
	}
	if (WasKeyPressedThisFrame(pKeyboardState, m_ToggleNormalMap))
	{
		m_ShowNormalMap = !m_ShowNormalMap;
	}
	if (WasKeyPressedThisFrame(pKeyboardState, m_ToggleRotation))
	{
		m_RotateObjects = !m_RotateObjects;
	}

	if (m_RotateObjects)
	{
		for (size_t i = 0; i < m_Meshes.size(); i++)
		{
			m_Meshes[i].worldTransform.Rotation.y += m_RadiansPerSecondForYRotation * pTimer->GetElapsed();

			m_Meshes[i].worldTransform.Rotation.y =
				m_Meshes[i].worldTransform.Rotation.y > PI_2 ? 0 :
				m_Meshes[i].worldTransform.Rotation.y < -PI_2 ? 0 : m_Meshes[i].worldTransform.Rotation.y;

			m_Meshes[i].worldMatrix = 
				Matrix::CreateScale(m_Meshes[i].worldTransform.Scale) *
				Matrix::CreateRotation(m_Meshes[i].worldTransform.Rotation) *
				Matrix::CreateTranslation(m_Meshes[i].worldTransform.Location);
		}
	}
}

bool dae::Renderer::WasKeyPressedThisFrame(const uint8_t* pKeyboardState, KeyState& keyState)
{
	if (pKeyboardState[keyState.Key])
	{
		if (keyState.IsPressed)
		{
			return false;
		}
		else
		{
			keyState.IsPressed = true;

			return true;
		}
	}
	else
	{
		keyState.IsPressed = false;
	}

	return false;
}

void Renderer::Render()
{
	//@START
	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);

	Vector2 currentPixelCoordinate{};
	Vector2 currentVertexPosA{};
	Vector2 currentVertexPosB{};
	Vector2 currentVertexPosC{};

	Vertex_Out* currentVertexA{nullptr};
	Vertex_Out* currentVertexB{nullptr};
	Vertex_Out* currentVertexC{nullptr};
	Vertex_Out currentInterpolatedVertex{ };

	Vector2 currentEdgeA{};
	Vector2 currentEdgeB{};
	Vector2 currentEdgeC{};
	
	ColorRGB finalColor{};
	
	int startPixelX{};
	int startPixelY{};
	int endPixelX{};
	int endPixelY{};

	bool isClockWiseTriangle{true};
	int vertexIncrement{};

	//
	float depthRemapped{};
	Vector3 binormal{};
	Matrix tangentSpaceAxis{};
	float phongExponent{};
	float specularValue{};

	float lambertCosine{};

	for (size_t meshIdx = 0; meshIdx < m_Meshes.size(); meshIdx++)
	{
		if (m_Meshes[meshIdx].primitiveTopology == PrimitiveTopology::TriangleList)
		{
			vertexIncrement = 3;
		}
		else if (m_Meshes[meshIdx].primitiveTopology == PrimitiveTopology::TriangleStrip)
		{
			vertexIncrement = 1;
		}


		std::vector<uint32_t>& triangleIndexes{ m_Meshes[meshIdx].indices };

		VertexTransformationFunction(m_Meshes[meshIdx]);

		std::vector<Vertex_Out>& transformedVertices = m_Meshes[meshIdx].vertices_out;

		for (size_t vertexIndex = 0; vertexIndex < triangleIndexes.size(); vertexIndex += vertexIncrement)
		{

			currentVertexPosA.x = transformedVertices[triangleIndexes[vertexIndex]].position.x;
			currentVertexPosA.y = transformedVertices[triangleIndexes[vertexIndex]].position.y;

			currentVertexA = &transformedVertices[triangleIndexes[vertexIndex]];

			if (m_Meshes[meshIdx].primitiveTopology == PrimitiveTopology::TriangleList ||
				isClockWiseTriangle)
			{
				isClockWiseTriangle = false;

				currentVertexB = &transformedVertices[triangleIndexes[vertexIndex + 1]];
				currentVertexC = &transformedVertices[triangleIndexes[vertexIndex + 2]];

				currentVertexPosB.x = transformedVertices[triangleIndexes[vertexIndex + 1]].position.x;
				currentVertexPosB.y = transformedVertices[triangleIndexes[vertexIndex + 1]].position.y;

				currentVertexPosC.x = transformedVertices[triangleIndexes[vertexIndex + 2]].position.x;
				currentVertexPosC.y = transformedVertices[triangleIndexes[vertexIndex + 2]].position.y;
			}
			else if (!isClockWiseTriangle)
			{
				isClockWiseTriangle = true;

				currentVertexB = &transformedVertices[triangleIndexes[vertexIndex + 2]];
				currentVertexC = &transformedVertices[triangleIndexes[vertexIndex + 1]];

				currentVertexPosB.x = transformedVertices[triangleIndexes[vertexIndex + 2]].position.x;
				currentVertexPosB.y = transformedVertices[triangleIndexes[vertexIndex + 2]].position.y;

				currentVertexPosC.x = transformedVertices[triangleIndexes[vertexIndex + 1]].position.x;
				currentVertexPosC.y = transformedVertices[triangleIndexes[vertexIndex + 1]].position.y;
			}

			//frustum clippling (x,y, z boundaries)
			if (((currentVertexA->position.x > 1 || currentVertexA->position.x < -1) ||
				 (currentVertexA->position.y > 1 || currentVertexA->position.y < -1) ||
				 (currentVertexA->position.w > m_Camera.farClippingDistance ||
				  currentVertexA->position.w < m_Camera.nearClippingDistance)) &&
			
				((currentVertexB->position.x > 1 || currentVertexB->position.x < -1) ||
				 (currentVertexB->position.y > 1 || currentVertexB->position.y < -1) ||
				 (currentVertexB->position.w > m_Camera.farClippingDistance ||
				  currentVertexB->position.w < m_Camera.nearClippingDistance)) &&
			
				((currentVertexC->position.x > 1 || currentVertexC->position.x < -1) ||
				 (currentVertexC->position.y > 1 || currentVertexC->position.y < -1) ||
				 (currentVertexC->position.w > m_Camera.farClippingDistance ||
				  currentVertexC->position.w < m_Camera.nearClippingDistance)))
			{
				if (m_Meshes[meshIdx].primitiveTopology == PrimitiveTopology::TriangleStrip &&
					vertexIndex != 0 && (vertexIndex % 3) == 0 && (vertexIndex % 2) != 0)
				{
					vertexIndex += 2;
				}

				continue;
			}

			//NDC to Screen Space
			currentVertexPosA.x = ((currentVertexPosA.x + 1) / 2) * m_Width;
			currentVertexPosA.y = ((1 - currentVertexPosA.y) / 2) * m_Height;

			currentVertexPosB.x = ((currentVertexPosB.x + 1) / 2) * m_Width;
			currentVertexPosB.y = ((1 - currentVertexPosB.y) / 2) * m_Height;

			currentVertexPosC.x = ((currentVertexPosC.x + 1) / 2) * m_Width;
			currentVertexPosC.y = ((1 - currentVertexPosC.y) / 2) * m_Height;

			//choose smallest
			startPixelX = currentVertexPosB.x < currentVertexPosA.x ? currentVertexPosB.x : currentVertexPosA.x;
			startPixelX = currentVertexPosC.x < startPixelX ? currentVertexPosC.x : startPixelX;

			startPixelY = currentVertexPosB.y < currentVertexPosA.y ? currentVertexPosB.y : currentVertexPosA.y;
			startPixelY = currentVertexPosC.y < startPixelY ? currentVertexPosC.y : startPixelY;

			//choose largest
			endPixelX = currentVertexPosB.x > currentVertexPosA.x ? std::ceil(currentVertexPosB.x) : std::ceil(currentVertexPosA.x);
			endPixelX = currentVertexPosC.x > endPixelX ? std::ceil(currentVertexPosC.x) : endPixelX;

			endPixelY = currentVertexPosB.y > currentVertexPosA.y ? std::ceil(currentVertexPosB.y) : std::ceil(currentVertexPosA.y);
			endPixelY = currentVertexPosC.y > endPixelY ? std::ceil(currentVertexPosC.y) : endPixelY;

			//check bounds
			if (endPixelX < 0 || endPixelY < 0 ||
				startPixelX >= m_Width || startPixelY >= m_Height)
			{
				continue;
			}

			startPixelX = startPixelX < 0 ? 0 : startPixelX;
			startPixelY = startPixelY < 0 ? 0 : startPixelY;


			endPixelX = endPixelX > m_Width ? m_Width : endPixelX;
			endPixelY = endPixelY > m_Height ? m_Height : endPixelY;


			//RENDER LOGIC
			for (int px{ startPixelX }; px < endPixelX; ++px)
			{
				for (int py{ startPixelY }; py < endPixelY; ++py)
				{

					currentPixelCoordinate = Vector2{ px + 0.5f, py + 0.5f };
					finalColor = { 0.f,0.f,0.f };

					if (Utils::isPointInTriangle(currentPixelCoordinate,
						currentVertexPosA,
						currentVertexPosB,
						currentVertexPosC))
					{

						currentEdgeA = currentVertexPosA - currentVertexPosB;
						currentEdgeB = currentVertexPosB - currentVertexPosC;
						currentEdgeC = currentVertexPosC - currentVertexPosA;

						//no need to divide by 2 because we only care about the ratio
						float triArea = Vector2::Cross(currentEdgeA, currentEdgeB);
						// ratio is scalar value that can be interpreted as how close the pixel is to the 
						// vertex that not part of this smaller triangle.
						float ratioA = (Vector2::Cross(currentEdgeB, currentPixelCoordinate - currentVertexPosB)) / triArea;
						float ratioB = (Vector2::Cross(currentEdgeC, currentPixelCoordinate - currentVertexPosC)) / triArea;
						float ratioC = (Vector2::Cross(currentEdgeA, currentPixelCoordinate - currentVertexPosA)) / triArea;

						float sum = ratioA + ratioB + ratioC;

						//normalize barycentric coordinates
						ratioA = ratioA / sum;
						ratioB = ratioB / sum;
						ratioC = ratioC / sum;

						//here the use of the non linear z is okay
						float currentDepth = 1/
							(
							(1.0/currentVertexA->position.z) * ratioA +
							(1.0/currentVertexB->position.z) * ratioB +
							(1.0/currentVertexC->position.z) * ratioC);

						//currentDepth >= 0  && currentDepth <= 1 &&
							
						if (currentDepth < m_pDepthBufferPixels[(px * m_Height) + py])
						{
							m_pDepthBufferPixels[(px * m_Height) + py] = currentDepth;

							float linearDepth = 1 /
								(
									(1.0 / currentVertexA->position.w) * ratioA +
									(1.0 / currentVertexB->position.w) * ratioB +
									(1.0 / currentVertexC->position.w) * ratioC);


							if (m_ShowDepth)
							{
								depthRemapped = Remap(currentDepth, 0.5f, 1.f);//Remap(currentDepth, 0.985f, 1.f);

								finalColor = ColorRGB{ depthRemapped , depthRemapped , depthRemapped };
							}
							else 
							{
								currentInterpolatedVertex.uv =

									(((currentVertexA->uv / (currentVertexA->position.w)) * ratioA) +
										((currentVertexB->uv / (currentVertexB->position.w)) * ratioB) +
										((currentVertexC->uv / (currentVertexC->position.w)) * ratioC)) * linearDepth;


								currentInterpolatedVertex.position =

									(((currentVertexA->position / (currentVertexA->position.w)) * ratioA) +
										((currentVertexB->position / (currentVertexB->position.w)) * ratioB) +
										((currentVertexC->position / (currentVertexC->position.w)) * ratioC)) * linearDepth;


								currentInterpolatedVertex.normal =

									(((currentVertexA->normal / (currentVertexA->position.w)) * ratioA) +
										((currentVertexB->normal / (currentVertexB->position.w)) * ratioB) +
										((currentVertexC->normal / (currentVertexC->position.w)) * ratioC)) * linearDepth;

								currentInterpolatedVertex.normal.Normalize();

								if (m_Meshes[meshIdx].material.NormalTexture != nullptr)
								{
									currentInterpolatedVertex.tangent =

										(((currentVertexA->tangent / (currentVertexA->position.w)) * ratioA) +
											((currentVertexB->tangent / (currentVertexB->position.w)) * ratioB) +
											((currentVertexC->tangent / (currentVertexC->position.w)) * ratioC)) * linearDepth;

									currentInterpolatedVertex.tangent.Normalize();

									binormal = Vector3::Cross(currentInterpolatedVertex.normal, currentInterpolatedVertex.tangent);
									tangentSpaceAxis = Matrix{
										currentInterpolatedVertex.tangent,
										binormal,
										currentInterpolatedVertex.normal,
										{0,0,0} };

									currentInterpolatedVertex.normal = m_Meshes[meshIdx].material.NormalTexture->SampleNormal(currentInterpolatedVertex.uv);

									//remap z since it is in range 0.5 to 1
									currentInterpolatedVertex.normal = 2 * currentInterpolatedVertex.normal;
									currentInterpolatedVertex.normal.x -= 1.f;
									currentInterpolatedVertex.normal.y -= 1.f;
									currentInterpolatedVertex.normal.z -= 1.f;

									currentInterpolatedVertex.normal = tangentSpaceAxis.TransformVector(currentInterpolatedVertex.normal);


								}

								if (m_ShowNormalMap)
								{
									finalColor = ColorRGB{ currentInterpolatedVertex.normal.x, currentInterpolatedVertex.normal.y, currentInterpolatedVertex.normal.z };
								}
								else
								{
									if (m_Meshes[meshIdx].material.DiffuseTexture != nullptr)
									{
										currentInterpolatedVertex.color = m_Meshes[meshIdx].material.DiffuseTexture->Sample(currentInterpolatedVertex.uv);
									}
									else
									{
										currentInterpolatedVertex.color = { 1,1,1 };
									}

									if (m_Meshes[meshIdx].material.GlossTexture != nullptr)
									{
										phongExponent = m_Meshes[meshIdx].material.GlossTexture->Sample(currentInterpolatedVertex.uv).r * m_Meshes[meshIdx].material.Shininess;
									}
									else
									{
										phongExponent = m_Meshes[meshIdx].material.DefaultPhongExponent * m_Meshes[meshIdx].material.Shininess;
									}

									if (m_Meshes[meshIdx].material.SpecularTexture != nullptr)
									{
										specularValue = m_Meshes[meshIdx].material.SpecularTexture->Sample(currentInterpolatedVertex.uv).r;
									}
									else
									{
										specularValue = m_Meshes[meshIdx].material.DefaultSpecular; //default
									}

									for (size_t lightIdx = 0; lightIdx < m_Lights.size(); lightIdx++)
									{
										lambertCosine = Vector3::Dot(currentInterpolatedVertex.normal, -m_Lights[lightIdx].Direction);

										lambertCosine = lambertCosine < 0 ? 0 : lambertCosine > 1 ? 1 : lambertCosine;


										finalColor += PixelShading(
											currentInterpolatedVertex,
											m_Lights[lightIdx], //incoming light direction
											(currentInterpolatedVertex.position.GetXYZ() - m_Camera.origin).Normalized(), //incoming view direction
											m_Ambient,
											lambertCosine,
											specularValue,
											phongExponent);

									}
								}

								
							}

							

							//Update Color in Buffer
							finalColor.MaxToOne();

							m_pBackBufferPixels[px + (py * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
								static_cast<uint8_t>(finalColor.r * 255),
								static_cast<uint8_t>(finalColor.g * 255),
								static_cast<uint8_t>(finalColor.b * 255));
						}

					}


				}
			}

			if (m_Meshes[meshIdx].primitiveTopology == PrimitiveTopology::TriangleStrip &&
				vertexIndex != 0 && (vertexIndex % 3) == 0 && (vertexIndex % 2) != 0)
			{
				vertexIndex += 2;
			}
		}
	}

	for (size_t i = 0; i < (m_Width * m_Height); i++)
	{
		m_pDepthBufferPixels[i] = INFINITY;
	}

	//@END
	//Update SDL Surface
	SDL_UnlockSurface(m_pBackBuffer);
	SDL_BlitSurface(m_pBackBuffer, 0, m_pFrontBuffer, 0);
	SDL_UpdateWindowSurface(m_pWindow);

	//reset back pixel buffer since there is a chance we won't iterate through every pixel with the meshes
	for (size_t i = 0; i < (m_Width * m_Height); i++)
	{
		m_pBackBufferPixels[i] = SDL_MapRGB(m_pBackBuffer->format,
			static_cast<uint8_t>(0),
			static_cast<uint8_t>(0),
			static_cast<uint8_t>(0));
	}
}

void Renderer::VertexTransformationFunction(Mesh& mesh) const
{
	//Todo > W1 Projection Stage

	mesh.vertices_out.resize(mesh.vertices.size());

	Vector4 currentPoint{0,0,0,1};

	//Matrix transformMatrix{ m_Camera.projectionMatrix * m_Camera.viewMatrix * mesh.worldMatrix};
	Matrix transformMatrix{ mesh.worldMatrix * m_Camera.viewMatrix * m_Camera.projectionMatrix };

	for (size_t i = 0; i < mesh.vertices_out.size(); i++)
	{
		currentPoint.x = mesh.vertices[i].position.x;
		currentPoint.y = mesh.vertices[i].position.y;
		currentPoint.z = mesh.vertices[i].position.z;

		//world space to camera space
		mesh.vertices_out[i].position = transformMatrix.TransformPoint(currentPoint);

		//Orthographic projection

		//scale based on distance
		if (mesh.vertices_out[i].position.w != 0)
		{
			mesh.vertices_out[i].position.x /= mesh.vertices_out[i].position.w;
			mesh.vertices_out[i].position.y /= mesh.vertices_out[i].position.w;
			mesh.vertices_out[i].position.z /= mesh.vertices_out[i].position.w;
		}
		
		mesh.vertices_out[i].normal = mesh.worldMatrix.TransformVector(mesh.vertices[i].normal);
		
		
		mesh.vertices_out[i].tangent = mesh.worldMatrix.TransformVector(mesh.vertices[i].tangent);
	

		//perspective distortion
		//mesh.vertices_out[i].position.x /= ((m_Width/(float)m_Height) * m_Camera.fov);
		//mesh.vertices_out[i].position.y /= m_Camera.fov;

	}

	//Model to World Space
	//World Space to camera space
	//Camera space to NDC coordinates (3D to 2D projection)
	//apply aspect ratio to coordinates
}

void Renderer::CopyVertexDataToVertexOut(Mesh& mesh) const {


	mesh.vertices_out.resize(mesh.vertices.size());

	for (size_t i = 0; i < mesh.vertices_out.size(); i++)
	{
		mesh.vertices_out[i].color		= mesh.vertices[i].color;
		mesh.vertices_out[i].uv			= mesh.vertices[i].uv;
	}
}

ColorRGB dae::Renderer::PixelShading(const Vertex_Out& vertex, const DirectionalLight& incomingLight, const Vector3& incomingViewDirection, const ColorRGB& ambient, float lambertCosine, float specularReflectance, float phongExponent) const
{

	switch (m_RenderMode)
	{
	case dae::RenderMode::Combined:

		return (BRDF::Lambert(specularReflectance, vertex.color) +
			BRDF::Phong(
				specularReflectance,
				phongExponent,
				incomingLight.Direction, //incoming light
				incomingViewDirection,
				vertex.normal)
			+ ambient) * lambertCosine * incomingLight.Intensity;

		break;
	case dae::RenderMode::ObservedArea:

		return ColorRGB{lambertCosine, lambertCosine , lambertCosine };

		break;
	case dae::RenderMode::Specular:
		return BRDF::Phong(
			specularReflectance,
			phongExponent,
			incomingLight.Direction,
			incomingViewDirection,
			vertex.normal);
		break;
	case dae::RenderMode::Diffused:
		return BRDF::Lambert(specularReflectance, vertex.color) + ambient;
		break;
	}

	return colors::Red;
}


bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}


