#pragma once
#include <vector>

#include "engine/ecs/tiny_ecs.hpp"
#include "engine/render/render_types.hpp"
#include "game/components.hpp"

class ECSRegistry
{
	std::vector<ContainerInterface*> registry_list;

public:
	// Manually created list of all components this game has
	ComponentContainer<Mesh*> meshPtrs;
	ComponentContainer<RenderRequest> renderRequests;
	ComponentContainer<ScreenState> screenStates;
	ComponentContainer<PollutionState> pollutionStates;
	ComponentContainer<DebugComponent> debugComponents;
	ComponentContainer<vec3> colors;

	// Platformer components
	ComponentContainer<Player> players;
	ComponentContainer<Enemy> enemies;
	ComponentContainer<Health> health;
	ComponentContainer<Stagger> staggers;
	ComponentContainer<Weakpoint> weakpoints;
	ComponentContainer<EliteEnemyState> eliteEnemyStates;
	ComponentContainer<EliteWeakpoints> eliteWeakpoints;
	ComponentContainer<EliteWeakpointMarkers> eliteWeakpointMarkers;
	ComponentContainer<BossFather> bossFathers;
	ComponentContainer<BossChildCore> bossChildCores;
	ComponentContainer<BossFightState> bossFightStates;
	ComponentContainer<BossTurret> bossTurrets;
	ComponentContainer<BossAnimationState> bossAnimationStates;
	ComponentContainer<BossHealthBar> bossHealthBars;
	ComponentContainer<BossUIElement> bossUIElements;
	ComponentContainer<EnemySpawner> enemy_spawners;
	ComponentContainer<Destructible> destructibles;
	ComponentContainer<Damage> damage;
	ComponentContainer<EnemyBullet> enemyBullets;
	ComponentContainer<Collision> collisions;
	ComponentContainer<Motion> motions;
	ComponentContainer<Inventory> inventory;
	ComponentContainer<Platform> platforms;
	ComponentContainer<Hitbox> hitbox;
	ComponentContainer<Input> inputs;
	ComponentContainer<Physics> physics;
	ComponentContainer<Skill_E> skill_e;
	ComponentContainer<Skill_Q> skill_q;
	ComponentContainer<Dropable> dropable;
	ComponentContainer<ItemComponent> itemComponents;
	
	ComponentContainer<Interactable> interactable;
	ComponentContainer<EvacuationExit> evacuationExit;

	//ui
	ComponentContainer<UIComponent> uiComponents;
	ComponentContainer<UITextButton> uiTextButtons;
	ComponentContainer<UIText> uiTexts;


	ComponentContainer<Tile> tiles;
	ComponentContainer<SpriteAnimation> spriteAnimations;
	ComponentContainer<UITag> uiTags;


	ComponentContainer<Projectile> projectiles;
	ComponentContainer<SwordRainProjectile> swordRainProjectiles;
	ComponentContainer<DeathTimer> deathTimer;

	ComponentContainer<TimedDestroy> timedDestroys;
	ComponentContainer<YingxuanAimParticle> yingxuanAimParticles;
	ComponentContainer<ProjectileTrailEmitter> projectileTrailEmitters;
	ComponentContainer<ProjectileTrailParticle> projectileTrailParticles;
	ComponentContainer<Hitstun> hitstuns;

	ComponentContainer<ExecutionDot> executionDots;
	ComponentContainer<ExecutionLaunched> executionLaunched;
	ComponentContainer<EnemyPathState> enemyPaths;


	ComponentContainer<CanTrade> canTrade;
	ComponentContainer<TradeAction> tradeAction;
	ComponentContainer<TradeRequests> tradeRequests;
	ComponentContainer<TradeResult> tradeResult;

	ComponentContainer<Dodge> dodges;
	ComponentContainer<ExecutionKnockback> executionKnockbacks;

	ComponentContainer<PlayerExecution> playerExecutions;
	ComponentContainer<BackgroundTag> backgroundTags;
	ComponentContainer<ParallaxBackground> parallaxBackgrounds;

	ComponentContainer<PlayerESkillCast> playerESkillCasts;
	ComponentContainer<PlayerQSkillCast> playerQSkillCasts;

	ComponentContainer<PolygonHitbox> polygonHitboxes;
	ComponentContainer<TutorialTrigger> tutorialTriggers;
	ComponentContainer<CharacterIdentity> characterIdentities;
	ComponentContainer<WeaponState> weaponStates;

	ComponentContainer<SkillItemInventory> skillItemInventories;
	ComponentContainer<SkillItemSlot> skillItemSlots;

	ComponentContainer<CombatStats> combatStats;

	ComponentContainer<YingxuanTag> yingxuanTags;
	ComponentContainer<TalismanResource> talismanResources;
	ComponentContainer<YingxuanMarkedTarget> yingxuanMarkedTargets;
	ComponentContainer<YingxuanStun> yingxuanStuns;
	ComponentContainer<YingxuanShield> yingxuanShields;

	ComponentContainer<StageClear> stageclears;


	// constructor that adds all containers for looping over them
	ECSRegistry()
	{
		registry_list.push_back(&meshPtrs);
		registry_list.push_back(&renderRequests);
		registry_list.push_back(&screenStates);
		registry_list.push_back(&pollutionStates);
		registry_list.push_back(&debugComponents);
		registry_list.push_back(&colors);

		// Platformer components
		registry_list.push_back(&players);
		registry_list.push_back(&enemies);
		registry_list.push_back(&health);
		registry_list.push_back(&staggers);
		registry_list.push_back(&weakpoints);
registry_list.push_back(&eliteEnemyStates);
		registry_list.push_back(&eliteWeakpoints);
		registry_list.push_back(&eliteWeakpointMarkers);
		registry_list.push_back(&bossFathers);
		registry_list.push_back(&bossChildCores);
		registry_list.push_back(&bossFightStates);
		registry_list.push_back(&bossTurrets);
		registry_list.push_back(&bossAnimationStates);
		registry_list.push_back(&bossHealthBars);
		registry_list.push_back(&bossUIElements);
		registry_list.push_back(&enemy_spawners);
		registry_list.push_back(&destructibles);
		registry_list.push_back(&damage);
		registry_list.push_back(&enemyBullets);
		registry_list.push_back(&collisions);
		registry_list.push_back(&motions);
		registry_list.push_back(&inventory);
		registry_list.push_back(&platforms);
		registry_list.push_back(&hitbox);
		registry_list.push_back(&inputs);
		registry_list.push_back(&physics);
		registry_list.push_back(&skill_e);
		registry_list.push_back(&skill_q);
		registry_list.push_back(&dropable);
		registry_list.push_back(&itemComponents);
		registry_list.push_back(&interactable);
		registry_list.push_back(&evacuationExit);
		
		registry_list.push_back(&uiComponents);
		registry_list.push_back(&uiTextButtons);
		registry_list.push_back(&uiTexts);

		registry_list.push_back(&tiles);

		registry_list.push_back(&projectiles);
		registry_list.push_back(&swordRainProjectiles);
		registry_list.push_back(&deathTimer);

		registry_list.push_back(&timedDestroys);
		registry_list.push_back(&yingxuanAimParticles);
		registry_list.push_back(&projectileTrailEmitters);
		registry_list.push_back(&projectileTrailParticles);
		registry_list.push_back(&hitstuns);

		registry_list.push_back(&executionDots);
		registry_list.push_back(&executionLaunched);
		registry_list.push_back(&dodges);
		registry_list.push_back(&executionKnockbacks);
		registry_list.push_back(&enemyPaths);

		registry_list.push_back(&canTrade);
		registry_list.push_back(&tradeAction);
		registry_list.push_back(&tradeRequests);
		registry_list.push_back(&tradeResult);

		registry_list.push_back(&playerExecutions);
		registry_list.push_back(&backgroundTags);
		registry_list.push_back(&parallaxBackgrounds);
		registry_list.push_back(&playerESkillCasts);
		registry_list.push_back(&playerQSkillCasts);
		registry_list.push_back(&polygonHitboxes);

		registry_list.push_back(&tutorialTriggers);
		registry_list.push_back(&characterIdentities);

		registry_list.push_back(&weaponStates);

		registry_list.push_back(&skillItemInventories);
		registry_list.push_back(&skillItemSlots);

		registry_list.push_back(&combatStats);
		registry_list.push_back(&yingxuanTags);
		registry_list.push_back(&talismanResources);
		registry_list.push_back(&yingxuanMarkedTargets);
		registry_list.push_back(&yingxuanStuns);
		registry_list.push_back(&yingxuanShields);
		registry_list.push_back(&stageclears);
		
	}

	void clear_all_components() {
		for (ContainerInterface* reg : registry_list)
			reg->clear();
	}

	void list_all_components() {
		printf("Debug info on all registry entries:\n");
		for (ContainerInterface* reg : registry_list)
			if (reg->size() > 0)
				printf("%4d components of type %s\n", (int)reg->size(), typeid(*reg).name());
	}

	void list_all_components_of(Entity e) {
		printf("Debug info on components of entity %u:\n", (unsigned int)e);
		for (ContainerInterface* reg : registry_list)
			if (reg->has(e))
				printf("type %s\n", typeid(*reg).name());
	}

	void remove_all_components_of(Entity e) {
		for (ContainerInterface* reg : registry_list)
			reg->remove(e);
	}
};

extern ECSRegistry registry;
