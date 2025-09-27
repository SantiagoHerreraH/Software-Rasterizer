#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>

#include "Maths.h"
#include "Timer.h"

namespace dae
{

	struct Camera
	{
		Camera() = default;

		Camera(const Vector3& _origin, float _fovAngle):
			origin{_origin},
			fovAngle{_fovAngle}
		{
		}


		Vector3 origin{};
		float fovAngle{90.f};
		float fov{ tanf((fovAngle * TO_RADIANS) / 2.f) };

		Vector3 forward{Vector3::UnitZ};
		Vector3 up{Vector3::UnitY};
		Vector3 right{Vector3::UnitX};

		float totalPitch{};
		float totalYaw{};

		float farClippingDistance{ 1000.f };
		float nearClippingDistance{ 1.f };

		Matrix invViewMatrix{}; //camera matrix
		Matrix viewMatrix{};//used to transform vertices
		Matrix projectionMatrix{};

		float MaxTranslationPerSecond{ 1 };//m/s
		float MaxRotationPerSecond{ 90.f * TO_RADIANS };//radians/s

		void Initialize(float _fovAngle = 90.f, Vector3 _origin = {0.f,0.f,0.f})
		{
			fovAngle = _fovAngle;
			fov = tanf((fovAngle * TO_RADIANS) / 2.f);

			origin = _origin;
		}

		void CalculateViewMatrix()
		{
			invViewMatrix = Matrix::CreateLookAtLH(origin, forward, right, up);
			viewMatrix = Matrix::Inverse(viewMatrix);
		}

		void CalculateProjectionMatrix(float aspectRatio)
		{
			projectionMatrix[0][0] = 1.f/(aspectRatio * fov);
			projectionMatrix[1][1] = 1.f / fov;
			projectionMatrix[2][2] = farClippingDistance/ (farClippingDistance - nearClippingDistance);
			projectionMatrix[2][3] = 1;
			projectionMatrix[3][2] = -(farClippingDistance * nearClippingDistance) / (farClippingDistance - nearClippingDistance);
			projectionMatrix[3][3] = 0;
		}

		void Update(Timer* pTimer)
		{
			const float deltaTime = pTimer->GetElapsed();

			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);

			Vector3 localSpaceCameraWorldDelta{};
			float deltaRotationX{};
			float deltaRotationY{};

			//this is also unreal's check order
			if (((mouseState & SDL_BUTTON(SDL_BUTTON_LEFT)) &&
				mouseState & SDL_BUTTON(SDL_BUTTON_RIGHT)) ||
				mouseState & SDL_BUTTON(SDL_BUTTON_MIDDLE))
			{
				SetMovement(true);

				localSpaceCameraWorldDelta.x = mouseX;
				localSpaceCameraWorldDelta.y = -mouseY;
			}
			else if (mouseState & SDL_BUTTON(SDL_BUTTON_LEFT))
			{
				SetMovement(true);
				localSpaceCameraWorldDelta.z = -mouseY;
				deltaRotationY = (float)mouseX * TO_RADIANS;
			}
			else if (mouseState & SDL_BUTTON(SDL_BUTTON_RIGHT))
			{
				SetMovement(true);

				deltaRotationX = -(float)mouseY * TO_RADIANS;
				deltaRotationY = (float)mouseX * TO_RADIANS;
			}
			else
			{
				SetMovement(false);
			}

			if (m_CanMove)
			{
				//Keyboard Input
				const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);

				if (pKeyboardState[SDL_SCANCODE_W])
				{
					localSpaceCameraWorldDelta.z += MaxTranslationPerSecond;
				}
				if (pKeyboardState[SDL_SCANCODE_S])
				{
					localSpaceCameraWorldDelta.z -= MaxTranslationPerSecond;
				}
				if (pKeyboardState[SDL_SCANCODE_A])
				{
					localSpaceCameraWorldDelta.x -= MaxTranslationPerSecond;
				}
				if (pKeyboardState[SDL_SCANCODE_D])
				{
					localSpaceCameraWorldDelta.x += MaxTranslationPerSecond;
				}
			}

			localSpaceCameraWorldDelta *= deltaTime;

			totalPitch += std::clamp(deltaRotationX, -MaxRotationPerSecond, MaxRotationPerSecond) * deltaTime;
			totalYaw += std::clamp(deltaRotationY, -MaxRotationPerSecond, MaxRotationPerSecond) * deltaTime;

			//Keep rotation within range to avoid overflow or underflow
			totalPitch =
				totalPitch > PI_2 ?  totalPitch - PI_2 :
				totalPitch < -PI_2 ? totalPitch + PI_2 :
				totalPitch;

			totalYaw =
				totalYaw > PI_2 ?  totalYaw - PI_2 :
				totalYaw < -PI_2 ? totalYaw + PI_2 :
				totalYaw;

			Matrix rotation = Matrix::CreateRotationX(totalPitch) * Matrix::CreateRotationY(totalYaw);

			right = rotation.GetAxisX();
			up = rotation.GetAxisY();
			forward = rotation.GetAxisZ();

			origin += rotation.TransformVector(localSpaceCameraWorldDelta); //local space movement to world space

			invViewMatrix = rotation * Matrix::CreateTranslation(origin);
			viewMatrix = Matrix::Inverse(invViewMatrix);
		}

		

	private:
		bool m_CanMove{ false };

		void SetMovement(bool canMove) {

			if (m_CanMove && !canMove)
			{
				m_CanMove = canMove;

				SDL_SetRelativeMouseMode(SDL_FALSE);

			}
			else if (!m_CanMove && canMove)
			{
				m_CanMove = canMove;

				SDL_SetRelativeMouseMode(SDL_TRUE);
			}
		}
	};
}
