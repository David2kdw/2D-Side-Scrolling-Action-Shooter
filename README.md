## Game

### Team Info
- **Team name:** The Reincarnation
- **Game name:** Tales of the Magic: Quarantine
- **Team members:**
    - Zheng Xu (25567520)
    - Luocheng Shi (64544398)
    - Zekai Yu (11545811)
    - Muzhi Li (95581567)

### Concept & Setting

A 2D side-scrolling combat shooter featuring magic weapons and a reaction attack inspired by Doom (2016) glory kills, and each character has their own action skill and ultimate skill. The player enters a map, fights enemies, and explores to obtain resources. In the full game loop, the player will retreat to headquarters to upgrade for the next entry.

For Milestone 1, the base system is not implemented, and exploration is early-stage; the focus is on delivering the core combat system and the initial playable 2D side-scrolling stage.

For Milestone 2, the base system is implemented in basic level. Currently, it includes the functions that allow the player to perform basic trading and store or retrieve resources from the inventory. The shape of the combat system is finalized; it adds multiple animation frames to improve visual expressiveness and implements active skill and ultimate skill system, significantly enhancing the depth and playability of the combat system.

### Controls

- **A/D**: move left or right
- **Space**: jump
- **Mouse move**: aim and move the crosshair
- **Left click**: hipshot
- **Right click (hold)**: aim mode
- **Right click (hold) + Left click**: precision shot
- **R**: reload / restart when game over
- **F**: interact with the evacuation exit
- **TAB**: open/close backpack and pause
- **Q**: ultimate skill
- **E**: active skill
- **Shift**: dash
- **Esc**: quit
- **1**: take the pill for healing
- **0**: show the FPS counter
- **Reaction attack**: Left click when the player is close to a stunned enemy
- **M**: View the print output in the terminal
- **N**: start measuring performance
- **B**: get average result by measuring performance

## How to Play

Use **A** and **D** to move left and right, **Space** to jump, and **Shift** to dash.

For combat, aim with the mouse. **Left click** fires a standard projectile with lower damage. **Hold right click** to enter aiming mode; while aiming, **left click** fires a powerful precision shot. Hitting an enemy’s weak point with a precision shot will stun them.

When an enemy is stunned, a **red crosshair** will appear on them. Move close to the enemy and **left click** on the red crosshair to perform a powerful execution.

Press **R** to reload, **Tab** to open the backpack, **F** to interact with the evacuation door, and **1** to use a healing item.

The player also has two skills: press **E** to use the basic skill, and **Q** to use the ultimate skill.

## Gameplay

The ultimate goal of the game is to defeat the boss. However, the boss room is locked at the start, and the player must first clear the other two stages to access it.

The player starts in the base. In the base, they can buy supplies from the shop and decide which items to bring into combat. The most basic resources are **ammo** and **healing items**, which can be obtained as drops from enemies and destructible crates. **Coins** can also be found as drops and are used to purchase items in the shop.

There are also several other types of items in the game, including **equipable skills**, **return-to-base items**, and **documents**. Equipable skills can only be purchased from the shop, and they provide effects such as increased damage or reduced skill cooldowns.

The player can see the **documents** in the backpack or the inventory; they can see some key **documents** in the inventory at the beginning of the game in order to know the information of the game’s world, and the collected **documents** on the map can help the player know what's happening to the individuals in the world of the game.

The game currently features **two playable characters**, each with different mechanics and abilities. The first character can switch between multiple weapons using the **mouse wheel**, and each weapon has a different type of precision shot effect. The second character has a limit on the number of normal shots that can be fired before they must recharge, but in return, those shots deal higher damage.

---

## Milestone 1

### Milestone Goals
- Player movement with gravity and jumping
- Aiming with crosshair and camera follow
- Hipshot firing
- Precision shot aiming with weak point detection
- Ammo and reload with inventory pickup
- Enemy AI with chase, melee and ranged attacks
- Stagger and stun system on weakpoint hits
- Reaction attacks (execution) on stunned enemies
- Enemy spawners and varied enemy types
- Evacuation exit interaction

### Milestone Required Elements

#### Textured Geometry
Sprites are rendered as textured quads using the textured shader with texture coordinates and indices. Entities submit `RenderRequest` with `TEXTURE_ASSET_ID` (player, enemies, items, crosshair, UI) to bind textures from `data/textures`.

#### 2D Transformations
Each entity uses `Motion` (`position`, `scale`, `angle`) to build a 2D transform via translate, scale, and rotate. A 2D projection matrix is applied for camera-space rendering.

#### Key-frame / State Interpolation
In `WorldSystem::step`, the camera position is interpolated toward the target each frame using:
`camera_pos = camera_pos + (cam_target - camera_pos) * alpha`
This smooths camera transitions.

### Milestone Creative Features
- **[1] Simple rendering effects — Basic (Zheng Xu)**  
  Simple rendering effects are implemented in the render system by setting shader uniforms during draw calls. Character animation is added based on multiple key frames.

- **[8] Basic physics — Basic (Luocheng Shi, Zekai Yu)**  
  Basic physics is handled by the `PhysicsSystem`. Each frame it applies gravity to vertical velocity and uses simple hitbox overlap checks to resolve collisions with platforms and enemies.

- **[20] External integration — Basic (Luocheng Shi)**  
  The project uses FreeType at `ext/freetype-2.14.0` for text rendering, plus GLFW for window and input, and GL3W for OpenGL loading. These are included and linked through CMake and used directly in the render and input code.

- **[21] Camera controls — Basic (Muzhi Li)**  
  Camera control is implemented in `WorldSystem::step` by computing a target camera position from the player, clamping it to level bounds, smoothing it with linear interpolation toward the target, and passing the result to the renderer. The camera matrix is built in `RenderSystem::createProjectionMatrix` by constructing a projection from `camera_top_left` using scale and translation, and sending that matrix to the shader as the `projection` uniform in `drawTexturedMesh`.

### Milestone Screenshots

#### img1
![Milestone 1 Screenshot 1](doc/imgs/img1.png)

When entering the game, the player is taken to the 2D side-scrolling stage. The player starts with **90 rounds** of magic (ammo) and can load **30 rounds** at a time. Each shot reduces available ammo; the player must reload when loaded ammo is empty, and can reload anytime while ammo is not fully loaded.

The player has two types of shooting: **hip** and **precision**. Hipshot (holding LMB) has a higher fire rate but lower damage and does not stun enemies, and it damages the closest enemy along the trajectory. Holding RMB enters aiming mode and allows precision shooting (press LMB), which has a lower fire rate but higher damage and can stun enemies by hitting the weak point (head).

#### img2
![Milestone 1 Screenshot 2](doc/imgs/img2.png)

With precision shooting, the player can stun an enemy with shooting the head and execute them when close. A red crosshair appears at the center of the stunned enemy. If the player moves the mouse onto that red crosshair, it triggers the execution, dealing significant damage.

#### img3
![Milestone 1 Screenshot 3](doc/imgs/img3.png)

There are three types of enemies: **basic**, **ranged**, and **heavy**. Basic and heavy enemies attack by melee, while ranged enemies attack with projectiles. The player starts with **100 health**; enemies deal damage, and the game ends when health reaches 0.

Enemies drop resources on defeat (currently magic/ammo and coins). The map includes an evacuation exit: when the player reaches it, they can press **F** to interact and must stay at the evacuation point for several seconds to evacuate. If the player leaves early, they must return and wait again.

## Milestone 2

### Milestone Engagement Criteria

For Milestone 2, our engagement goal is to deliver a stable, playable 2D side-scrolling shooter that keeps the player engaged through movement, combat, and short-term tactical decision-making. At this stage, the core gameplay loop is already functional: the player can move through the level, engage enemies in real time, manage combat resources such as ammunition, and respond to threats using multiple combat options rather than relying on a single repetitive action. Compared with Milestone 1, the project has moved beyond basic combat and character control into a more complete gameplay experience with clearer player feedback and more meaningful moment-to-moment interaction. Other than that, the inventory and trading system in the base provided more playability during the game loop.

This milestone satisfies our engagement criteria by strengthening both action variety and game feel. Systems such as precision shooting, executions, dodging, ultimate/skill charge mechanics, cooldown or status feedback all make combat more dynamic and rewarding, while enemy reactions and player-state changes create a stronger sense of responsiveness during play. Other than that, the base system's core mechanics also provide significant depth of gameplay, enriching progression and resource management. In summary, these features support a gameplay experience that is not only technically functional but also more engaging, readable, and strategically interesting.

### Milestone Required Elements

#### Game AI

We implemented state and decision tree driven enemy AI in `src/game/enemy.cpp`. Each enemy evaluates a shared decision tree which is built using `build_enemy_decision_tree`. Conditions are: is in line of sight, is in attack range, should retreat, etc., the output decisions are Patrol, Attract, Retreat, Chase, etc. It also switches between states such as Idle, Chase, Attack, and Stunned, producing different movement and attack behaviours. The same tree is reused across multiple enemy types, satisfying the requirement for a reusable decision tree.

#### Mesh-based Collision

Our project includes mesh-based collision detection for gameplay interactions, which is more complicated than the rectangle-only checks. In particular, the interaction between each character and the interaction between the projectile and characters are based on the system of polygon hitbox instead of the rectangle hit box from M1, there are multiple vertices marked on each type of character, and these vertices make a unique hitbox for each of the characters.

#### Tutorial

In the start screen, there is a section called tutorial. We added an in-game tutorial system with a dedicated tutorial mode and tutorial map that teaches players core mechanics through contextual prompts placed directly in the level. Beyond the simple helping page, when the player reaches each tutorial trigger zone, different tutorial images are shown above the trigger location to explain movement, combat, and related mechanics in context.

#### Animation

Beyond the static sprites, we are using sprite-based animation for both the main character and enemies. Based on the basic animation from M1, the player has more animated states for movement and gameplay actions, such as execution, walking while aiming, and jumping. We also added the systems for action skills and ultimate skills, and both have their own unique animations.

#### Assets

Compared with M1, we replaced placeholder visuals with a more integrated set of gameplay and presentation assets that reflect the intended style of the final game. The current build includes character sprites, enemy sprites, projectile and hit effects, UI panels, crosshair assets, tutorial prompt images, and background/environment textures, all of which are actively used in gameplay systems such as shooting, executions, skills, tutorial guidance, and menu/UI display. Especially the background/environment textures and the new UI panels provide a unique artistic expression that fits our game.

#### FPS Counter

We implemented an on-screen FPS counter to monitor runtime performance during gameplay. The counter can be toggled on or off by the player during play; the FPS display is toggled with the `0` key.

### Milestone Creative Features

#### [14] Simple path finding (Muzhi Li)

This is implemented via A* grid search. The `TileGrid` provides walkable and blocked tiles, and enemies request paths through `astar_find_path` (`src/game/astar_pathfinding.cpp`). `PathPlanningSystem` periodically recomputes paths for enemies and stores them in `EnemyPathState`. During movement, `apply_path_movement` steps through `PathResult::steps`, handling jump and drop actions and translating tile steps into horizontal velocity and jump impulses.

#### [19] Reloadability (Zekai Yu)

Add JSON to the project. Players are able to save and load a maximum of 3 savefiles. When players add items in inventory to their backpack and deploy. The game will automatically save inventory without what they add to the backpack to prevent players using force close such as alt+f4 to avoid loss when they are close to dying in the game. After player evacuation. The game will save what they brought out from level to inventory.

#### [24] Basic integrated assets (Zheng Xu)

To enrich the animation system and artistic elements, we create additional animation key frames and art assets, such as backgrounds and environment textures, to meet the requirements for visual expressiveness. We create new artistic resources using the LLM, Photoshop, and personal art creation.

### Milestone Screenshots

#### img4
![Milestone 2 Screenshot 4](doc/imgs/img4.png)

Compared to the M1, we create the starting screen, and the player can start a new game, load game, enter the tutorial section or quit the game

#### img5
![Milestone 2 Screenshot 5](doc/imgs/img5.png)

In the tutorial section, the player would enter a simple stage that guides them through how to play the game. When the player approaches tutorial trigger areas, the game displays context-specific guidance directly in the level to teach mechanics such as movement, combat, and interaction.

#### img6
![Milestone 2 Screenshot 6](doc/imgs/img6.png)

When the player either enters a new game or loads a game, they go to the region that shows the game's save bar. The player can select one of the bars to create a new saving date or overwrite the existing one; they can also load the existing loaded data. The game would only save when the player enters the map, or exits the map by either evacuating or dying in the stage.

#### img7
![Milestone 2 Screenshot 7](doc/imgs/img7.png)

#### img8
![Milestone 2 Screenshot 8](doc/imgs/img8.png)

#### img9
![Milestone 2 Screenshot 9](doc/imgs/img9.png)

When we load the game, we will enter the base. In this place, the player can select the playable character (right now we only have one), do trading with money in the inventory, and bring resources into the backpack before deploying onto the stage.

#### img10
![Milestone 2 Screenshot 10](doc/imgs/img10.png)

In the game stage, we have multiple destructible containers all around the map. The player can break them, and it would provide different types of resources

#### img11
![Milestone 2 Screenshot 11](doc/imgs/img11.png)

The system of active skill and ultimate skill is implemented. It can be triggered by pressing E with the action skill and pressing Q with the ultimate skill. For this prototyped character, the effect of the action skill is to charge the value of the ultimate skill by costing the current loaded magic in proportion, and they can charge it at most 50 out of 100 of the ultimate skill bar. For the ultimate skill, it would knock back and take heavy damage with all enemies around the character, and any enemy that survives enters a long hit stun state

#### img12
![Milestone 2 Screenshot 12](doc/imgs/img12.png)

When the character’s HP reach to 0, the screen would pop up to indicate that the player is dead. The player needs to press R to go back to base. Since the player died in the stage, they would also lose all the resources that they brought from the base and collected from the map.

## Milestone 3

### Milestone Engagement Criteria

- **Combat Variety:** The player should be pushed to use different tools instead of solving every encounter with one repeated input pattern.
  - **M3 status:** This criterion is satisfied more strongly than in M2. In particular, the elite enemy changes the usual weakpoint flow by forcing leg targeting and execution timing, while the boss fight requires the player to reposition around the father and attack the core rather than simply damage the nearest target. At the same time, for the specific type of character, the player can switch weapons by scrolling the mouse wheel, which can affect the attack performance of precision shooting.

- **Enemy Pressure and Readability:** Enemies should create pressure, but their threats still need to be understandable enough for the player to react with movement, spacing, and timing.
  - **M3 status:** This criterion is mostly satisfied. Normal enemies, elite enemies, and the boss now create different forms of pressure, while the boss uses distinct attack categories such as Slam, Lunge Shove, Turn Sweep, Charge Rush, and Rapid Combo. The boss animation system improves readability, although the fight still needs further polish in presentation and tuning. One current limitation is that, outside of the boss fight, enemy attacks still do not have dedicated attack animations yet, so this part of readability still needs improvement in a later milestone.
- **Run-to-Base Loop Engagement:** A run should not be isolated from progression, the return to base should matter and support preparation for the next deployment.
  - **M3 status:** This criterion is satisfied. The player can still move between combat maps and the base, save and load, trade, manage inventory, and prepare a loadout before re-entering combat. This keeps the gameplay loop from being only stage combat and supports longer-form engagement through resource planning between runs.

### Milestone Required Elements

#### Memory Management

- For Milestone 3, we tested memory management by checking whether temporary gameplay entities were properly cleaned up during repeated deployment and return-to-base transitions. To make this easier to verify, we added a registry snapshot debug function that prints the sizes of important ECS groups at runtime, including enemies, enemy spawners, projectiles, enemy bullets, destructibles, tutorial triggers, and enemy pathfinding entities. We added the function name debug_print_registry_snapshot to world_system.cpp, which prints ECS groups at runtime; the player can view the print output in the terminal by pressing the M key.
- We collected snapshots at three main stages: during a deployment, after returning to base, and after deploying again. During gameplay, entity counts changed in ways that matched the current game state. For example, the number of enemy path entities increased with the number of active enemies, instead of growing uncontrollably. Projectile and enemy bullet counts also returned to zero when no longer active.
- The most important result was that after returning to base, combat-related temporary entities dropped back to zero. This included enemies, spawners, projectiles, enemy bullets, destructibles, tutorial triggers, and enemy paths. We then redeployed and observed that the second deployment did not exhibit abnormal growth compared to the first. This suggests that scene transitions are cleaning up temporary gameplay entities correctly instead of letting them accumulate over time.
- As part of this process, we also reviewed the main cleanup paths for temporary entities in the gameplay systems. Based on the tests completed so far, we did not observe obvious memory hoarding during repeated deployment/base cycles in the current build.


#### Realtime Performance
- To evaluate real-time performance for Milestone 3, we added frame-time instrumentation to the main gameplay update loop and measured the average runtime cost of several major systems during play. The profiling breakdown tracked total frame time together with enemy update work, pathfinding, boss-related updates, and physics/combat processing. We sampled these values across multiple gameplay situations, including low-pressure gameplay, normal combat, and high-pressure combat with more active enemies and interactions. We added the function debug_print_performance_snapshot to world_system.cpp, which prints ECS groups at runtime. The player can start measuring performance by pressing key N and get the average result by pressing key B.
- The profiling results showed that the game remained well within real-time performance requirements in the tested scenarios. Average sampled frame cost increased from approximately 0.11 ms in a very light gameplay case, to about 1.93 ms in a more active combat case, and to about 3.89 ms in a heavier combat case. Even in the heaviest sampled case, the measured frame time remained comfortably below the frame budget required for responsive, real-time gameplay.
- The main bottlenecks identified by profiling were enemy update logic and physics/combat processing. In the heaviest sampled combat case, enemy-related work averaged about 2.16 ms per frame and physics/combat-related work averaged about 1.64 ms per frame, making them the two largest contributors to frame cost. By comparison, pathfinding remained relatively small in the tested scenes, at roughly 0.08 ms per frame, and boss-related work was negligible in these samples.
- As part of this work, we added runtime profiling instrumentation to the main update loop so that system costs could be measured directly during gameplay, rather than relying solely on the FPS counter. This enabled identifying where frame time was actually spent and confirming that the current build runs in real time without obvious stuttering in the tested scenarios. Further optimization can still focus on enemy update logic and physics/combat-heavy moments in later milestones, but the main runtime bottlenecks for Milestone 3 have been identified and documented.


### Milestone Creative Features

- **[2] Parallax scrolling backgrounds — Basic (Muzhi Li)**  
  We implemented a layered background system using 3 independently rendered background images for the far,
  middle, and near scenery. Each layer is assigned a different horizontal movement factor and is updated based
  on the camera’s progress across the level, so the near layer moves the most and the far layer moves the least.

- **[15] Advanced decision-making — Advanced (Muzhi Li)**  
  We implemented a reward/penalty-based boss decision system for the father in the boss fight. Instead of selecting attacks through a fixed script, the boss evaluates multiple candidate attacks using scores based on player distance, whether the player is flanking or pressuring the core, recent dash-through behavior, phase restrictions, and repetition penalties. The final attack is then chosen through weighted random selection from the scored options. The main code is in `src/game/boss_system.cpp`, especially `BossSystem::update_father_memory`, `BossSystem::select_attack`, and `BossSystem::score_attack`.
- **[23] Audio feedback — Basic (Zheng Xu)**  
  We added an audio feedback feature to improve response during gameplay. This feature plays different sound effects for important gameplay events, such as combat actions, hits, interactions, and other state changes, providing the player with audio feedback in addition to visual cues. The implementation involved connecting gameplay events to the audio system and triggering the appropriate sound effects at the correct points in the game loop and interaction logic.


### Milestone Screenshots

#### img13
![Milestone 3 Screenshot 13](doc/imgs/img13.png)
Boss fight

#### img14
![Milestone 3 Screenshot 14](doc/imgs/img14.png)
New Base where player can walk around

#### img15
![Milestone 3 Screenshot 15](doc/imgs/img15.png)
More characters with different skills

#### img16
![Milestone 3 Screenshot 15](doc/imgs/img16.png)
For the character Fence, the player can switch the weapon by scrolling the mouse wheel. It have different charactistic for each weapons: pistol can stunned the enemies; the shotgun can shot with multiple pill and push back the enemies; the magnum can create hugh damage and push enemies back even further

## Milestone 4

### Milestone Engagement Criteria

#### Combat Variety

One of our core engagement goals is to ensure that combat is not repetitive and that players must make meaningful choices during fights. In Milestone 4, this criterion is satisfied through our aiming and precision-shot system. Standard left-click shooting remains available, but it is generally weaker and functions mainly as an emergency option rather than the optimal strategy. Players are encouraged to aim carefully, use precision shots effectively, and take advantage of stun and execution opportunities. This criterion is also supported by the addition of two distinct playable characters. These characters are not simple visual reskins; instead, they offer meaningfully different combat mechanics and playstyles. As a result, players are encouraged to approach combat differently depending on the character they choose.

#### Enemy Pressure and Evacuation Challenge

Another core engagement goal is to create pressure during combat and make evacuation feel challenging rather than automatic. In Milestone 4, this criterion is satisfied by the variety of enemy types and the way they combine to pressure the player. The game includes two melee enemy types, including a tankier variant with higher health, as well as a ranged enemy that often becomes a major source of incoming damage. In addition, the elite enemy creates especially strong pressure because it takes significantly more time and effort to deal with. This forces the player to decide whether to fight it or disengage and focus on survival. Based on our cross-play feedback, the game now provides a meaningful level of difficulty. When several enemies are active at once, successfully escaping and reaching evacuation requires careful movement, target prioritization, and skill usage. Players cannot rely only on basic left-click attacks if they want to survive consistently.

#### Boss Fight Challenge and Player Skill Expression

A further engagement goal is to provide a boss encounter that tests the player’s mastery of the game’s combat mechanics. In Milestone 4, this criterion is satisfied by the boss’s phase-based difficulty scaling. As the fight progresses, the boss gains access to more attack patterns and uses them more frequently. This increases the challenge over time and requires the player to respond more precisely under pressure.

#### Stage Clear Summary

When the player successfully evacuates the map, a summary page appears in the level, showing the time, enemies eliminated, resources held, and remaining pollution. It would help the player know how they did during gameplay and congratulate them for what they did to succeed.

#### Readable Document

When the player starts a new game, they can see a couple of documents that provide key information about the game’s world, including the playable characters, the background of the disaster, and the story of the final boss. The player can also collect the readable documents in the map, and these collectable documents show the various conditions of the individuals during the disaster in the world, which include the page of a diary, the newspaper, and the government report

### Milestone Required Elements

#### Memory Management

For Milestone 4, we tested memory management by checking whether temporary gameplay entities were properly cleaned up across repeated gameplay cycles in the final build, including deployment, combat, evacuation, returning to base, and redeployment. To verify this, we used the `debug_print_registry_snapshot` function in `world_system.cpp`, which prints the sizes of important ECS groups at runtime, including enemies, enemy spawners, projectiles, enemy bullets, destructibles, tutorial triggers, and enemy pathfinding entities. The player can view this output in the terminal by pressing the **M** key. Across the tested gameplay loops, entity counts changed in ways that matched the current game state, and combat-related temporary entities returned to zero after leaving combat and returning to base. After redeploying, we did not observe abnormal growth compared to earlier runs, which suggests that temporary entities are being cleaned up correctly rather than accumulating over time. Based on the tests completed for the final build, we did not observe obvious memory hoarding or abnormal accumulation in the tested scenarios.

#### Realtime Performance

For Milestone 4, we evaluated real-time performance by adding frame-time instrumentation to the main gameplay update loop and measuring the runtime cost of major systems during play in the final build, including enemy updates, pathfinding, boss-related logic, and physics/combat processing. Using the `debug_print_performance_snapshot` function in `world_system.cpp`, we sampled performance across low-pressure gameplay, normal combat, heavier combat, and boss encounters. The results showed that the game remained within real-time performance requirements in the tested scenarios, with the main cost coming from enemy update logic and physics/combat processing during heavier combat. Overall, the final build ran without obvious input lag or stuttering in the situations we tested.

### Milestone Creative Features

#### [5] Particle systems — Advanced (Zekai Yu)

For milestone 4, we added particular effects to projectiles and Yingxuan’s precision shot aiming. When the character is Yingxuan and the player is holding RMB, black-and-white pixels will be generated and rise. When a playable character is shooting, a bullet trail will be shown, with specific effects. For this system, we create lots of small entities with random speed, position, color… and use shaders instead of normal sprite assets.

#### [27] Story elements — Advanced (Zheng Xu)

For milestone 4, we added a significant number of readable documents in the game. The player can collect them on the map, and important documents can also be found in the inventory. The player can read the documents by inspecting them and learn the background information of the entire game from them.

### Milestone Screenshots

#### img17
![Milestone 4 Screenshot 17](doc/imgs/img17.png)
Particle effect when aiming

#### img18
![Milestone 4 Screenshot 18](doc/imgs/img18.png)
Lots of collectible documents

#### img19
![Milestone 4 Screenshot 19](doc/imgs/img19.png)
After defeating the boss there will be a quote and then end credits

#### img20
![Milestone 4 Screenshot 20](doc/imgs/img20.png)
New artistic expression of base

#### img21
![Milestone 4 Screenshot 21](doc/imgs/img21.png)
Summary after stage clear

#### img22
![Milestone 4 Screenshot 22](doc/imgs/img22.png)
New artistic expression of items' icon