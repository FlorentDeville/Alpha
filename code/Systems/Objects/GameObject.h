/********************************************************************************/
/* Copyright (C) 2025 Florent Devillechabrol <florent.devillechabrol@gmail.com>	*/
/********************************************************************************/

#pragma once

#include "Core/Collections/Array.h"

#include "Core/Guid/Guid.h"

#include "Systems/Objects/Object.h"
#include "Systems/GameComponent/TransformComponent.h"
#include "Systems/Reflection/ReflectionStandardTypes.h"

ENABLE_REFLECTION(Systems, GameObject)

namespace Systems
{
	class GameComponent;
	class GameContext;
	class GameMessage;

	//Event orders :
	// Loading
	//		Constructor
	//		PostLoad
	//		OnStart (called only once in game and in editor)
	//		OnStartGame (called only once in game)
	//		Update (called every frame)
	// Unloading
	//		OnDestroyGame (called once only in game )
	//		OnDestroy (called once in game and in editor)
	//		Destructor
	//
	class GameObject : public Object
	{
	public:
		GameObject();
		GameObject(const std::string& name);

		virtual ~GameObject();

		//Called only once before the first Update in game and in editor.
		virtual void OnStart(GameContext* pWorld);

		//Called only once before the first Update in game only.
		virtual void OnStartGame();

		//Called every frame
		virtual void Update(float dt);

		//Called every frame after Update
		virtual void PostUpdate();

		//Called before deleting the gameobjet after the last Update.
		virtual void OnDestroy(GameContext* pWorld);

		//Called before deleting the gameobjet after the last Update in game only.
		virtual void OnDestroyGame();

		virtual void HandleMessage(const GameMessage& msg);

		void SetGuid(const Core::Guid& guid);
		const Core::Guid& GetGuid() const;

		void SetName(const std::string& name);
		const std::string& GetName() const;

		TransformComponent& GetTransform();
		const TransformComponent& GetTransform() const;

		const Core::Array<GameComponent*>& GetComponents() const;
		void AddComponent(GameComponent* pComponent);
		void RemoveAllComponents(); //Remove the all components from the array of components. Do not delete the components.

		const GameComponent* FindComponent(const Core::Guid& guid) const;
		GameComponent* FindComponent(const Core::Guid& guid);
		template<typename T> T* FindComponent();

		void PostLoad() override;

	private:
		std::string m_name;
		
		Core::Guid m_guid;

		//by default all game objects have a transform
		TransformComponent m_transform;

		//Define an array of component.
		Core::Array<GameComponent*> m_components;

		START_REFLECTION(Systems::GameObject)
			ADD_BASETYPE(Systems::Object)
			ADD_FIELD_ATTR(m_guid, Core::ReadOnly | Core::Hidden)
			ADD_FIELD(m_name)
			ADD_FIELD(m_transform)
			ADD_FIELD(m_components)
		END_REFLECTION()
	};

	template<typename T> T* GameObject::FindComponent()
	{
		for (GameComponent* pComponent : m_components)
		{
			if (T* pTypedComponent = pComponent->Cast<T>())
				return pTypedComponent;
		}

		return nullptr;
	}

	GameObject* CreateNewGameObject(const Core::TypeDescriptor* pType);

	template<typename T, typename... Args> T* CreateNewGameObject(Args... args)
	{
		T* ptr = Systems::CreateObject<T, Args...>(args...);
		ptr->SetGuid(Core::Guid::GenerateNewGuid());
		ptr->GetTransform().SetGuid(Core::Guid::GenerateNewGuid());
		return ptr;
	}

	template<typename T, typename... Args> void CreateNewGameObjectInPlace(T* ptr, Args... args)
	{
		Systems::CreateObjectInPlace<T, Args...>(ptr, args...);
		ptr->SetGuid(Core::Guid::GenerateNewGuid());
		ptr->GetTransform().SetGuid(Core::Guid::GenerateNewGuid());
	}
}
