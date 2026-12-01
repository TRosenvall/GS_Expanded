> Design document by Tarosie, filed 1 December 2026. Not started. Everything up to "Final Vision"
> is the document as written. [Notes against the repo](#notes-against-the-repo) at the end is
> commentary added when it was filed.

# GOLDEN SUN: HARVEST OF WEYARD
## Game Design Document (GDD)

**Project:** Golden Sun ROM Hack  
**Working Title:** Golden Sun: Harvest of Weyard  
**Genre:** Farming Simulation / Life Simulation / JRPG / Meta-Narrative  
**Primary Inspiration:** Stardew Valley, Golden Sun, Harvest Moon  
**Platform:** Game Boy Advance  
**Project Status:** Concept and pre-production  
**Document Version:** 1.0

---

# 1. Executive Summary

Golden Sun: Harvest of Weyard is a fully playable farming and life simulation game embedded within a Golden Sun ROM hack.

The player unlocks the game by visiting Garet's house three years after the original prologue. Garet has acquired a Game Boy Advance and a copy of Harvest of Weyard, which he introduces to Isaac.

The game subsequently becomes permanently accessible through Isaac's pause menu.

Harvest of Weyard is a surprisingly sophisticated life simulator in which players establish a home, cultivate crops, raise animals, explore, craft, develop relationships, participate in the local economy, and build a life in Weyard.

However, the game is not entirely isolated from the main adventure.

Actions performed by Isaac in the main Golden Sun game can influence Harvest of Weyard's economy, NPC dialogue, prices, and world conditions. Conversely, the farmer can eventually become a recognizable character within the main Golden Sun adventure.

The most significant progression sequence involves the farmer purchasing a Game Boy Advance and a copy of Golden Sun within Harvest of Weyard. This unlocks a solo challenge version of Golden Sun, where the farmer attempts to complete the adventure without party members.

Eventually, the farmer can acquire the legendary Wheat Sword, defeat Doom Dragon, and become the most powerful optional final boss in the original Golden Sun adventure.

If the farmer completes this challenge, they replace the Wise One at the summit of Mars Lighthouse.

The farmer becomes the final obstacle to Isaac's adventure.

**Central Design Philosophy:**

Every absurd feature must first be a legitimate, enjoyable game mechanic. The humor should emerge naturally from the interaction between otherwise serious gameplay systems.

# 2. Design Pillars

## 2.1 A Genuine Life Simulator

Harvest of Weyard must be enjoyable independently of its connection to Golden Sun.

Players should be able to spend dozens of hours farming, exploring, developing relationships, and improving their property without ever pursuing the recursive Golden Sun storyline.

The farming experience should be rewarding, with meaningful progression and a satisfying daily gameplay loop.

## 2.2 A Living Weyard

The farming simulator and main adventure should share selected world-state variables.

The two games should feel like different perspectives on the same world.

The player's actions in one game can produce unexpected consequences in the other.

## 2.3 Earned Absurdity

The more ridiculous the eventual payoff, the more seriously its underlying progression should be implemented.

The Wheat Sword must be genuinely difficult to acquire.

The solo Golden Sun challenge must be genuinely challenging.

The farmer must earn the right to become the final boss.

## 2.4 Recursive Gameplay

The game should progressively blur the distinction between the main game and the game within the game.

The farmer plays Golden Sun. The farmer can meet Isaac. Isaac can encounter the farmer.

Eventually, the farmer's actions directly influence the conclusion of Isaac's adventure.

# 3. Unlocking Harvest of Weyard

## 3.1 Original Prologue

During the original Golden Sun prologue, Isaac encounters Garet attempting to retrieve an unusually heavy case.

Isaac convinces Garet that the case isn't worth the effort.

Garet abandons it and joins Isaac.

The contents of the case are initially unknown.

## 3.2 Three Years Later

Three years after the prologue, Isaac can visit Garet's house.

Garet has recovered the abandoned case.

Inside, he has acquired a Game Boy Advance and a copy of Harvest of Weyard.

The player can interact with Garet and initiate a short conversation.

The conversation establishes that Garet has become surprisingly interested in farming games.

The player can try Harvest of Weyard.

## 3.3 Permanent Unlock

After the initial interaction, Harvest of Weyard becomes permanently available through the pause menu.

**Menu location:**

Pause Menu → Isaac's Profile → Harvest of Weyard

The game maintains a separate save structure from the primary Golden Sun adventure.

Leaving Harvest of Weyard does not erase its progress.

# 4. Harvest of Weyard: Core Gameplay

## 4.1 Character Creation

The player creates an original character.

Customization should include:

- Name
- Appearance
- Hair and clothing
- Skin tone
- Starting equipment
- Farm name

The farmer is an independent character who exists within Weyard.

They are not an alternate version of Isaac.

## 4.2 Starting Property

The farmer begins with a neglected property outside a small Weyard village.

The initial property contains:

- A small house
- A limited farming area
- Basic farming tools
- A small amount of currency
- Access to nearby forests and waterways

The player gradually expands the property.

## 4.3 Farming

Farming is the primary gameplay loop.

Features include:

- Seasonal crops
- Soil preparation
- Watering
- Fertilization
- Crop quality
- Harvesting
- Seed production
- Crop processing
- Greenhouse construction

Elemental Psynergy can eventually improve farming efficiency.

Examples:

- Growth accelerates plant development.
- Douse provides irrigation.
- Whirlwind assists with harvesting.
- Heat-related Psynergy powers specialized equipment.
- Move helps rearrange heavy farming objects.

Psynergy should provide convenience rather than eliminate the underlying farming mechanics.

## 4.4 Animals

Players can acquire and raise animals.

Potential animals include:

- Chickens
- Cows
- Sheep
- Pigs
- Fantasy creatures native to Weyard

Animals produce resources that can be sold or processed.

Higher-quality animals require better facilities and more attention.

## 4.5 Mining and Exploration

The surrounding world contains caves, forests, waterways, and ruins.

Exploration provides:

- Minerals
- Rare crafting materials
- Seeds
- Artifacts
- Fishing locations
- Hidden treasure
- Optional encounters

Some locations contain Psynergy-based environmental puzzles.

## 4.6 Crafting

Players can craft:

- Furniture
- Tools
- Decorations
- Farm equipment
- Food
- Clothing
- Building materials
- Specialized farming equipment

Crafting should provide meaningful economic and progression benefits.

## 4.7 Relationships

NPCs have individual schedules, personalities, preferences, and dialogue.

Players can develop friendships and romantic relationships.

Potential features include:

- Friendship progression
- Gifts
- Special conversations
- Festivals
- Marriage
- Family development
- Household upgrades

The farmer's relationships should persist into later game content.

If the farmer eventually appears in the main Golden Sun adventure, their relationship status can influence dialogue.

## 4.8 Daily Schedule

The farming simulator uses an independent calendar and day/night cycle.

A typical day consists of:

1. Morning farm maintenance.
2. Crop and animal management.
3. Visiting the village.
4. Gathering resources or exploring.
5. Selling goods and purchasing supplies.
6. Returning home.
7. Sleeping and advancing the calendar.

The player should be free to prioritize activities.

There should be no requirement to perform every activity every day.

# 5. Economy and Inter-Game Interaction

One of the defining features of Harvest of Weyard is its interconnected economy.

The farming simulator maintains an independent economy, but selected variables respond to Isaac's actions in the main adventure.

## 5.1 Economic Variables

The economy tracks:

- Supply
- Demand
- Local production
- Regional prosperity
- Commodity prices
- Transportation availability
- Resource scarcity

Prices should respond to both farming activity and main-game events.

## 5.2 Main Adventure Influences

Examples:

| Main-game event | Farming-game consequence |
|---|---|
| Isaac purchases large quantities of herbs | Herb prices increase |
| Isaac floods the market with valuable gems | Gem prices decrease |
| Isaac restores a lighthouse | Regional prosperity increases |
| A region experiences monster attacks | Agricultural production decreases |
| A major trade route becomes unavailable | Imported goods become expensive |
| Isaac acquires significant wealth | Certain luxury goods become more expensive |

The economy should not change arbitrarily.

Each adjustment should have an identifiable cause.

## 5.3 Economic Feedback

The farmer's activities can also influence the main adventure.

For example:

- Excessive farming production can affect local merchant inventories.
- A prosperous farm can attract traveling merchants.
- Certain agricultural products can become available to Isaac.
- A successful farmer can become a recognizable local personality.

The economy should be deterministic enough that players can understand its behavior, but complex enough to produce interesting surprises.

# 6. Meeting the Farmer in the Main Adventure

The farmer eventually becomes an NPC in the original Golden Sun world.

This is a major narrative feature.

The farmer's appearance and dialogue depend on their Harvest of Weyard save.

Possible variations include:

- Clothing and appearance reflect character customization.
- The farmer may mention their property.
- They may discuss their spouse or children.
- Their dialogue reflects their economic circumstances.
- Their inventory can reflect items they have produced.
- They may recognize Isaac.

The farmer should not immediately reveal their importance.

Initially, they are simply another Weyard resident.

As the player's progress increases, additional interactions become available.

# 7. The Recursive Golden Sun Game

## 7.1 Purchasing a Game Boy Advance

After sufficient progression, the farmer can purchase a Game Boy Advance from a specialty merchant.

This is a major milestone.

The Game Boy Advance is a physical item that can be placed inside the farmer's home.

The player can interact with it.

## 7.2 Purchasing Golden Sun

The farmer can eventually purchase a copy of Golden Sun.

The cartridge is added to the farmer's inventory.

Using the Game Boy Advance launches a playable version of Golden Sun.

This version is a specially adapted solo challenge.

The farmer is playing Golden Sun inside Golden Sun, which is itself running inside Golden Sun.

## 7.3 Solo Challenge Rules

The farmer begins the adventure without party members.

The challenge is designed around a single character.

Rules:

- No conventional party recruitment.
- No party switching.
- Enemy encounters are balanced for solo combat.
- Bosses are rebalanced.
- Equipment progression is important.
- Djinn and Psynergy remain central.
- Healing and resource management become especially important.

The farmer must complete the adventure independently.

The difficulty should be substantial but fair.

## 7.4 Recursive Progression

The farmer's Golden Sun cartridge should support further progression.

Potential sequence:

1. Purchase Golden Sun.
2. Complete the solo challenge.
3. Unlock Golden Sun: The Lost Age.
4. Complete its solo challenge.
5. Acquire the Wheat Sword.
6. Defeat Doom Dragon.

The exact relationship between the two cartridges and the challenge campaign can be determined during implementation.

The important requirement is that the farmer's eventual Wheat Sword progression is earned through actual gameplay.

# 8. The Legendary Wheat Sword

## 8.1 Historical Reference

The Wheat Sword is a famous Golden Sun community hoax.

It originated from a joke weapon and was expanded into an elaborate fake acquisition guide by GameFAQs contributor RyuKenshin.

The original guide is preserved by Golden Sun Universe:

https://goldensunwiki.net/wiki/Fandom:Wheat_Sword/Forging_the_Wheat_Sword_FAQ

Harvest of Weyard should implement the Wheat Sword as a genuine weapon, using the original joke's statistics and quest progression as its foundation.

## 8.2 Purchasing the Guide

The complete Wheat Sword forging guide is an actual collectible book within Harvest of Weyard.

It can be purchased from a traveling merchant.

The book should be exceptionally expensive.

Suggested initial price: 25,000 coins.

The player must save up to afford it.

The guide is a permanent inventory item and can be read at any time.

It contains the full Wheat Sword acquisition instructions, adapted to the farmer's solo Golden Sun adventure.

The guide should not automatically complete quest objectives.

The player must follow its instructions and obtain the required items.

## 8.3 Wheat Sword Quest

The original guide's progression should be preserved as faithfully as practical.

The following is the intended quest structure.

### Stage A: The Initial Discovery

Prerequisite: The farmer must possess the Laughing Fungus.

1. Obtain the Bone in Lemuria.
2. Give the Bone to the dog.
3. Receive Seeds.
4. Travel to Prox.
5. Use Growth on the Seeds.
6. Climb the resulting vine.
7. Find the Lost Proxian.
8. Learn about a hidden cave in Lemuria.
9. Explore the cave.
10. Obtain the Rare Stone.
11. Give the Rare Stone to the healer in Madra.
12. Receive four Silver Goblets.
13. Distribute the Goblets to the mayors of Madra, Alhafra, Daila, and Contigo.

### Stage B: The Anemos Crater

14. Enter the newly accessible cave in Anemos Crater.
15. Fight Dullahan.
16. Obtain the Small Jewel.
17. Take the jewel to Sol Sanctum.
18. Open the hidden door.
19. Discover Saturos and Menardi fighting each other.
20. Obtain Saturos' Armor after their confrontation.
21. Give the armor to the mayor of Prox.
22. Receive the Bottle of Fire.

### Stage C: The Penguins

23. Travel to E Tundaria Islet.
24. Give the Bottle of Fire to the penguins.
25. Fight the penguins.
26. Cook the defeated penguins using the Bottle of Fire.
27. Obtain Cooked Penguins.
28. Give the cooked penguins to the hungry child in Alhafra.
29. Receive a Coupon.
30. Use the Coupon at the Contigo game-ticket machine.
31. Win the Super Potion.
32. Give the Super Potion to Jenna, making her immortal.

### Stage D: Doom Dragon and the Crossbone Isles

33. Fight Doom Dragon with Jenna alone.
34. Jenna falls into the lighthouse.
35. Isaac and Felix jump in after her.
36. They arrive at Crossbone Isles.
37. Discover that Jenna has been kidnapped by Red Face, Deadbeard's brother.
38. Defeat Red Face using Kraden's Philosophy ability.
39. Obtain the Cell Key and Time Cube.
40. Equip the Time Cube and learn Time Travel.

### Stage E: The Lost Lemurian

41. Travel back in time to Lemuria.
42. Meet Piers.
43. Receive the mysterious locked box.
44. Return to the present.
45. Meet Piers in Madra.
46. Give him the box.
47. Discover the cave beneath his uncle's bed.
48. Find the Lost Lemurian.
49. Receive the Super Lucky Medal.
50. Use it at Lemuria's fountain.
51. Obtain the Hilt of Fields.

### Stage F: The Mermaid Queen

52. Garet takes the Hilt of Fields and complains that it has no blade.
53. He throws it into the ocean.
54. A mermaid appears and gives the party Bubble.
55. Travel underwater.
56. Use Mind Read on the right guard of the Mermaid Queen's chamber.
57. Give the password to the left guard.
58. Meet the Mermaid Queen.
59. Receive the Coral Key.
60. Use the Coral Key at Mercury Lighthouse.
61. Find the Mercury Star.
62. Take the Star.
63. Alex appears and demands its return.
64. Use Garet's Pyroclasm and Jenna's Serpent Fume to defeat Alex.
65. Take Alex's Bag of Things.
66. Find the Key inside.

### Stage G: Alternate Weyard

67. Use the Key at the hidden Anemos Sanctum glitch.
68. Enter the portal.
69. Arrive at the bottom of Gaia Falls.
70. Discover an alternate Weyard where humans are evil and monsters are good.
71. Meet the friendly vermin.
72. Receive another Hilt of Fields.
73. Garet attempts to take the hilt again.
74. Isaac uses Ground on Garet.
75. Sheba takes the hilt and slaps Garet.
76. Take the hilt to Champa.
77. Speak with Briggs' grandmother.
78. Learn that another piece is required.

### Stage H: The Wheat Metal

79. Travel to Tolbi.
80. Return Babi's Cloak Ball to his former advisor, Iodem.
81. Receive Babi's Chest.
82. Use another Key from Alex's bag to open the chest.
83. Obtain High Quality Flour.
84. Travel to Contigo.
85. Trade Alex's bag for the remaining Corn.
86. Take three Corn and the High Quality Flour to Sunshine in Yallam.
87. Sunshine forges the Wheat Metal.

### Stage I: Feizhi and the Forging

88. Return to Champa.
89. Meet Feizhi.
90. Feizhi discovers Felix has not given Isaac the Gold Ring.
91. Feizhi defeats Felix.
92. Isaac takes the Gold Ring.
93. Feizhi gives Isaac the Mythril Gloves.
94. Feizhi kisses Isaac.
95. Jenna becomes jealous and slaps Isaac.
96. Take the Hilt of Fields and Wheat Metal to Briggs' grandmother.
97. She combines the two materials in the forge.
98. The material splits into four pieces resembling the four Lighthouses.
99. The Wheat Sword is created.

### Stage J: Wielding the Sword

100. Isaac attempts to lift the sword and fails.
101. The other characters also fail.
102. Sheba uses the Mythril Gloves to lift it.
103. Sheba gives the gloves to Jenna.
104. Jenna successfully lifts the sword.
105. Alex appears and demands his bag back.
106. Jenna strikes Alex with the Wheat Sword.
107. Jenna gives the gloves and sword to Felix.
108. Felix equips the Wheat Sword.

For the farmer's solo version, these events should be adapted to the farmer's character and available NPCs while preserving their essential jokes and progression.

The Laughing Fungus should remain an important prerequisite.

If it is missing during the forging sequence, the alternate Kraden encounter should occur, as described in the original FAQ.

The quest should be extensive, surprising, and intentionally ridiculous.

## 8.4 Wheat Sword Statistics

The original guide specifies:

**Weapon Class:** Long Sword

| Attribute | Effect |
|---|---:|
| Attack | +250 |
| Venus Power | +20 |
| Venus Resistance | +20 |
| Mars Power | +20 |
| Mars Resistance | +20 |
| Mercury Power | +20 |
| Mercury Resistance | +20 |
| Jupiter Power | +20 |
| Jupiter Resistance | +20 |
| Critical Hits | Increased |
| Attack Cap | Removes 999 limit |

### Dutch Farmer Unleash

The Wheat Sword's signature unleash is called **Dutch Farmer**.

Original probability distribution:

| Number of Hits | Probability |
|---:|---:|
| 1 | 37% |
| 3 | 29% |
| 6 | 17% |
| 8 | 12% |
| 10 | 5% |

The probabilities total 100%.

The original guide also describes a special damage formula that makes the Wheat Sword unusually powerful.

The ROM hack should preserve its exaggerated power while ensuring the farmer's solo challenge remains playable.

# 9. Defeating Doom Dragon

The Wheat Sword is not the end of the farmer's progression.

The farmer must actually defeat Doom Dragon.

This is the ultimate challenge within the recursive Golden Sun game.

The encounter should be balanced around the farmer's solo equipment and abilities.

The fight should require:

- Understanding of elemental interactions.
- Effective Djinn management.
- Appropriate equipment.
- Healing strategy.
- Psynergy resource management.
- Proper use of the Wheat Sword.

Defeating Doom Dragon marks the completion of the farmer's Golden Sun challenge.

The farmer returns to their ordinary life in Harvest of Weyard.

The player can continue farming.

However, a major flag is now set in the primary Golden Sun save.

**The farmer has become eligible to replace the Wise One at Mars Lighthouse.**

# 10. The Farmer as the Final Boss

## 10.1 Trigger

When Isaac and his party reach the summit of Mars Lighthouse, the normal Wise One encounter is replaced if the farmer has completed the solo Golden Sun challenge and defeated Doom Dragon.

The farmer appears instead.

The Wise One is absent.

The farmer is now the final and most powerful optional boss in the main adventure.

## 10.2 Presentation

The farmer should retain their customized appearance.

Their clothing, equipment, and weapon should reflect their actual Harvest of Weyard and solo Golden Sun save.

They should wield the Wheat Sword.

The encounter should feel like a legitimate Golden Sun final boss, not a simple joke battle.

## 10.3 Boss Title

**THE DUTCH FARMER**

Optional subtitle:

*The One Who Reaps What Others Have Sown.*

## 10.4 Dialogue

The farmer should behave remarkably casually.

Suggested introduction:

Isaac: "Who are you?"

Farmer: "Oh. Hey. I've been looking for you."

Isaac: "What happened to the Wise One?"

Farmer: "I don't know. Anyway, I need you to stop."

Isaac: "Stop what?"

Farmer: "You're messing up the economy."

The farmer then initiates combat.

## 10.5 Boss Mechanics

The farmer uses the actual equipment and abilities acquired during the solo challenge.

Possible mechanics:

- Wheat Sword physical attacks.
- Dutch Farmer unleash.
- Elemental Psynergy.
- Djinn abilities.
- Summons.
- Healing.
- Defensive buffs.
- Equipment-specific effects.

The farmer should not be artificially restricted to make the encounter easier.

A player who spends 100 hours optimizing their farmer should face a correspondingly powerful boss.

## 10.6 Adaptive Difficulty

The boss's statistics should be generated from the farmer's saved character data.

Relevant variables include:

- Level.
- Attack.
- Defense.
- Agility.
- Luck.
- Current equipment.
- Djinn.
- Psynergy.
- Weapon unleash.
- Acquired abilities.

The implementation should include safeguards against extreme or invalid values.

## 10.7 Victory

If Isaac defeats the farmer, the original adventure can proceed toward its normal conclusion.

The farmer should have a unique defeat sequence.

Suggested final dialogue:

"Well, that's unfortunate. I was really hoping to finish my harvest."

The farmer is removed from the battlefield.

The player receives a unique achievement or completion flag.

## 10.8 Defeat

If the farmer defeats Isaac's party, a unique alternate ending occurs.

The farmer successfully prevents Isaac from completing his mission.

The final screen reads:

**WEYARD HAS BEEN SAVED.**

*Your crops are ready for harvesting.*

This ending should be humorous without undermining the seriousness of the main Golden Sun story.

# 11. Additional Humor and World-Building

The game should contain humor throughout its ordinary systems, not just the major recursive storyline.

Examples:

## 11.1 NPC Dialogue

Blacksmith:

"Whoever wrote this Wheat Sword guide has absolutely no understanding of metallurgy."

Librarian:

"I've read this three times. I'm fairly certain it's illegal."

Traveling Merchant:

"Ah, yes. The Wheat Sword. I've heard legends. Terrible investment, though."

Garet:

"Wait. You paid HOW MUCH for a book about making a sword out of wheat?"

## 11.2 Modern Economic Problems

Weyard should experience recognizable modern problems in a fantasy setting.

Examples:

- Student loans through Kolima Academy.
- Mortgages through the Tolbi real estate guild.
- Inflation caused by Alchemy.
- Unreasonable employment conditions.
- Subscription-based lighthouse maintenance.
- Gig-economy delivery work.
- Rising agricultural costs.
- Retirement savings.
- Workplace burnout.

The comedy comes from treating these problems as ordinary parts of life in a world where people can manipulate the elements.

# 12. Save Architecture and Data Persistence

Harvest of Weyard requires an independent save structure.

The system must retain progression when the player returns to the main Golden Sun adventure.

## 12.1 Main Save Data

The main Golden Sun save should store:

- Harvest of Weyard unlocked.
- Farmer save initialized.
- Farmer character identifier.
- Major economy modifiers.
- Farmer meeting events.
- Farmer Golden Sun purchase.
- Farmer solo challenge completion.
- Wheat Sword acquisition.
- Doom Dragon victory.
- Farmer final boss eligibility.
- Farmer final boss outcome.

## 12.2 Farmer Save Data

The farming simulator should store:

- Character customization.
- Farm name.
- Property upgrades.
- Crop information.
- Animal information.
- Inventory.
- Currency.
- Crafting progression.
- Relationship values.
- Calendar.
- Economic variables.
- Purchased books and collectibles.
- Game Boy Advance ownership.
- Golden Sun cartridge ownership.
- Solo challenge progress.
- Equipment and character statistics.

## 12.3 Save Integrity

The farmer's save must persist independently.

Returning to the main adventure must never reset the farming simulator.

The farmer's final boss statistics should be reconstructed from valid saved data rather than hardcoded.

The game should gracefully handle incomplete or corrupted optional progression data.

# 13. Technical Implementation

## 13.1 General Architecture

The project should separate the farming simulator from the main Golden Sun adventure as much as the ROM architecture permits.

Recommended conceptual modules:

- HarvestGameManager
- FarmerSaveManager
- FarmerCharacter
- FarmingSystem
- CropManager
- AnimalManager
- CraftingManager
- RelationshipManager
- EconomyManager
- WorldEventManager
- RecursiveGameManager
- WheatSwordQuestManager
- FarmerBossManager

These are logical responsibilities, not necessarily literal code modules.

## 13.2 Shared World State

The main game and Harvest of Weyard should communicate through a small, explicitly defined shared-state structure.

This avoids requiring the farming game to understand every internal detail of the original adventure.

For example:

Main Adventure → Shared World State → Harvest of Weyard

Harvest of Weyard → Farmer Progression Data → Main Adventure

## 13.3 Resource Constraints

The Game Boy Advance has limited memory and processing resources.

The farming simulator should use:

- Reusable maps.
- Compact tile sets.
- Efficient sprite reuse.
- Limited simultaneous NPCs.
- Compact persistent data.
- Small dialogue tables.
- Carefully managed memory allocation.

The recursive Golden Sun game should reuse existing game assets wherever possible.

The farming simulator should prioritize gameplay systems over graphical complexity.

## 13.4 Development Strategy

The farming simulator should be developed incrementally.

Recommended order:

1. Unlock event and menu integration.
2. Independent save structure.
3. Character movement.
4. Farm map and basic interaction.
5. Crop growth and harvesting.
6. Inventory and currency.
7. Shops and economy.
8. NPC schedules.
9. Crafting.
10. Relationships.
11. Main-game economy interactions.
12. Recursive Game Boy Advance.
13. Solo Golden Sun challenge.
14. Wheat Sword quest.
15. Farmer final boss.

Each milestone should be independently playable and testable.

# 14. Development Priorities

## Priority 1: Foundational Systems

- Garet's house unlock.
- Pause-menu integration.
- Persistent farmer save.
- Farming map.
- Basic farming.
- Inventory.
- Currency.
- Shops.

## Priority 2: Complete Life Simulator

- Crop variety.
- Animals.
- Crafting.
- Exploration.
- NPC schedules.
- Relationships.
- Property upgrades.
- Seasonal events.

## Priority 3: Interconnected World

- Shared economy.
- Main-game event reactions.
- Farmer appearance in the main adventure.
- Dialogue variations.
- Economic feedback.

## Priority 4: Recursive Golden Sun

- Game Boy Advance purchase.
- Golden Sun cartridge purchase.
- Playable solo challenge.
- Equipment progression.
- Doom Dragon encounter.

## Priority 5: Wheat Sword and Final Boss

- Traveling merchant guide purchase.
- Full Wheat Sword quest.
- Laughing Fungus prerequisite.
- Wheat Sword implementation.
- Dutch Farmer unleash.
- Doom Dragon victory flag.
- Mars Lighthouse replacement encounter.
- Alternate endings.

# 15. Acceptance Criteria

The project should not be considered complete until the following are satisfied.

### Farming Simulator

- [ ] Unlockable through Garet's house.
- [ ] Permanently accessible from the pause menu.
- [ ] Independent persistent save.
- [ ] Functional farming loop.
- [ ] Crop growth and harvesting.
- [ ] Inventory and economy.
- [ ] Functional shops.
- [ ] Exploration.
- [ ] NPC interactions.
- [ ] Crafting.
- [ ] Relationship progression.

### Interconnected Systems

- [ ] Main-game events affect selected farming prices.
- [ ] Farmer progression persists across both games.
- [ ] Farmer can appear as an NPC in the main adventure.
- [ ] Farmer dialogue reflects their saved state.

### Recursive Game

- [ ] Farmer can purchase a Game Boy Advance.
- [ ] Farmer can purchase Golden Sun.
- [ ] Solo challenge is playable.
- [ ] Doom Dragon can be defeated.
- [ ] Wheat Sword can be obtained.
- [ ] Wheat Sword statistics are implemented.
- [ ] Dutch Farmer unleash uses the original probability distribution.

### Final Encounter

- [ ] Farmer replaces the Wise One when eligible.
- [ ] Farmer appearance reflects customization.
- [ ] Farmer equipment reflects actual progression.
- [ ] Farmer uses the Wheat Sword.
- [ ] Farmer uses acquired Psynergy and Djinn.
- [ ] Boss difficulty reflects saved character statistics.
- [ ] Unique victory and defeat sequences work.

# 16. Open Design Questions

The following decisions should be resolved during detailed implementation planning.

1. **Starting location:** Which Weyard village should serve as the farmer's home?
2. **Calendar:** Should the simulator use a conventional four-season calendar?
3. **Marriage:** Which existing Golden Sun characters, if any, can become relationship candidates?
4. **Economy:** How aggressively should main-game actions affect farming prices?
5. **Game Boy Advance:** Should the farmer purchase an actual physical console item that can be placed in their home?
6. **Recursive cartridge:** Should the farmer purchase Golden Sun and The Lost Age separately?
7. **Solo challenge:** Should the farmer play a fully adapted version of The Lost Age, or a combined challenge campaign?
8. **Wheat Sword:** How closely can the original guide's locations, events, and dialogue be recreated?
9. **Farmer boss:** Should the farmer be an entirely optional encounter or the required final encounter after completing the recursive storyline?
10. **Postgame:** What happens to the farmer after defeating Isaac?

# 17. Final Vision

Golden Sun: Harvest of Weyard should feel like an impossible amount of game hidden inside another game.

At first, it is a simple Easter egg discovered at Garet's house.

Then it becomes a farming simulator.

Then it becomes a life simulator.

Then it develops an interconnected economy.

Then the farmer buys a Game Boy Advance.

Then the farmer starts playing Golden Sun.

Then the farmer acquires the Wheat Sword.

Then the farmer defeats Doom Dragon.

And finally, Isaac reaches the summit of Mars Lighthouse and discovers that the person who has been quietly growing turnips for the last hundred hours is now the greatest threat Weyard has ever known.

The player should have to stop and think:

**"Wait. Did I just spend 100 hours training the final boss?"**

That is the ultimate goal of Harvest of Weyard.

A genuinely enjoyable game, an elaborate community in-joke, and a completely unexpected expansion of the Golden Sun universe.

---

# Notes against the repo

Added by Claude when filing the document. These are observations about how the design meets the
code as it stands, not changes to the design.

- **It is a second game, not a feature.** A farming and life simulator with schedules, crafting,
  relationships and an economy is larger than the work that joined the two Golden Sun games. The
  document's own order (section 13.4) is the right one: each step has to be playable before the
  next.
- **What the engine already gives it.** A farm is an ordinary map with an ordinary scene. Walking,
  talking, shops, inventory, Psynergy on the field (Growth, Douse, Move), item icons and menus all
  exist. Tile changes that persist (a tilled, watered, planted square) are the new part: the engine
  changes map tiles in play, but nothing saves them.
- **The save is the first hard problem.** The cartridge's save memory holds three adventure files
  and is nearly full. A farm with crops, animals, relationships and a calendar needs its own
  space, which means fewer adventure files, a larger save chip (which real cartridges and some
  emulators would have to match), or a very compact farm. Decide this before anything else.
- **"Golden Sun inside Golden Sun" does not need a game inside a game.** The solo challenge can be
  a new kind of file in the same engine: one character, rebalanced enemy tables, its own flag. The
  expanded build already keeps a per-file "book" and separate balance tables per book; a "solo"
  book is the same idea.
- **The farmer as a boss from saved data** is practical. The battle engine builds a unit's
  statistics from tables at the start of a fight, and enemies can already be given Psynergy, Djinn
  effects and unleashes. Reading those from a save instead of a table is new, and the document's
  safeguard against invalid values matters here.
- **Where the Wise One is.** In The Lost Age the Wise One meets both parties at the top of Mars
  Lighthouse and calls up the Doom Dragon. Replacing that meeting touches the ending of Book 2,
  with Felix's and Isaac's parties both present, not an encounter in Book 1.
- **Menu placement.** There is no "Isaac's Profile" entry in the pause menu today. The status
  screen is the nearest thing; an added pause-menu icon is the simpler route.
- **The Wheat Sword quest (section 8.3) retells a fan's work.** The steps follow RyuKenshin's
  GameFAQs guide, which the document credits. Shipping the quest and the in-game book should come
  with that credit, and asking the author first would be right.
- **It departs from the originals, by intent,** like the camp system. It belongs behind its own
  switch or in its own build beside the faithful release.
