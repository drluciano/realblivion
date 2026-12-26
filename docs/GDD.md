# Realblivion game design

**Design target.** This describes the intended experience. Exact tuning, UI layouts, technical methods and individual examples remain subject to testing. [Decisions](DECISIONS.md) records commitments.

## 1. The exchange

Read stance and distance, prepare a line of attack, commit weight, resolve contact, then recover or exploit an opening. Aim for the deliberate duels of Kingdom Come, the swing control of Chivalry and the dark fantasy intensity of Blood of Dawnwalker. Use Tarkov as a reference for reading localized injury. Build original systems.

### Attacking

Quick attacks use recent intentional mouse movement. Holding attack prepares a deliberate line. Allow feints and redirection in windup. After commitment, torso rotation can accelerate or drag the swing within limits set by grip, inertia, reach, fatigue and footing. Looking around alone never attacks. Test eight cut directions including overheads, plus thrusts. Track the striking edge through motion. A wall, shield or opposing weapon can interrupt the path before it reaches flesh.

### Defending

A directional guard places equipment in the path of a blow. A held block absorbs load, a timed parry redirects it and a deflection uses angle to reduce effort. A successful interception may open a riposte. Chambering meets an incoming attack with a properly aligned counterattack. A shield covers the area it occupies even when lowered. Residual force may compromise grip or posture despite intact protection.

A tired fighter stopping a hammer with a short blade may lose grip. A rested fighter stepping off line can redirect the same blow and counter. Test both outcomes without guaranteed parry windows overriding contact.

### Control sketch for playtesting

| Input | Proposed action |
|---|---|
| Mouse motion, tap or hold left button | Select direction, quick attack or prepare and release |
| Tap or hold right button | Parry or sustain guard |
| Left while guarding | Contextual counter |
| Wheel up / down, middle click | Thrust / overhead, cancel during windup |
| Q / E | Kick or shove / interact or grapple |
| Alt / Shift / Ctrl | Freelook / sprint / crouch |
| Space with direction | Combat sidestep |
| R / X / C | Sheathe or draw / grip or stance / cast |

Resolve conflicts with jump, interaction, menus and existing bindings in a playable test. Keep actions rebindable, allow reversed direction, separate sensitivity and dead zones, and offer optional indicators. No forced lock or attack snapping. Later map sticks, triggers and contextual actions to the same intents. Consider gyro and haptics independently.

## 2. Footwork and close range

Short evasions move the body out of danger without invulnerability. A lunge adds reach and recovery time. Pivots maintain orientation. Backpedaling and overextension on slopes invite a stumble. Wider stances trade mobility for stability.

Evaluate momentum, support leg, terrain, load distribution, incoming impulse, current action, injury and fatigue. Escalate from a corrective step to an interrupted swing, buckled knee, knockdown or uncontrolled fall. Secondary impacts can cause further injury. A fall is conditional.

At close range allow shoves, kicks, bashes, binds, disarms, pommel strikes, half-swording, clinches, sweeps, tackles, pins, ground fighting and contextual finishers. Test escape and counterplay before adding extended holds. A strong unarmed fighter should threaten a swordsman inside the weapon's reach.

## 3. Protection and anatomy

Resolve the first credible contact along the weapon path. Consider speed, striking surface, edge alignment, angle and effective mass. Check coverage, padding, mail, plate, craftsmanship, material, condition and enchantments. Pass residual force and penetration into the contacted region. Track repeated contacts within one swing so several frames of contact cannot multiply the same wound.

Investigate actual equipment coverage, including gaps. If geometry is inaccessible, compare authored protection zones against exposed and covered examples. Preserve the visible-coverage objective. Distinguish iron, steel, silver, ebony, glass and Daedric equipment through testable material profiles. Dulling, chipping, denting and breakage should affect handling or protection.

| Tool | Opportunity |
|---|---|
| Dagger / longsword | Close gaps / versatile cuts and thrusts |
| Greatsword / spear | Control space / maintain distance |
| Axe / mace / warhammer | Hook a shield / transfer blunt force / deform protection |
| Bow | Strike a distant exposed region along a projectile path |

Start with sided regions. Long term, represent skin, soft tissue, muscles, tendons, bones, joints, vessels, nerves and vital organs where they change outcomes. Separate functional impairment, bleeding, pain and consciousness. A clean strike to an exposed vital region can be fatal regardless of level.

| Injury | Observable consequence |
|---|---|
| Hand or wrist damage | Weak grip, altered guard, possible drop |
| Shoulder or upper arm wound | Shortened reach and slower recovery |
| Calf, ankle or tendon injury | Unload that side, limp, reduced push-off |
| Knee damage | Buckling under weight and difficulty rising |
| Rib or lung injury | Labored breathing and poor stamina recovery |
| Head or eye injury | Disorientation or impaired vision with comfort options |
| Severe bleeding | Weakness progressing toward unconsciousness |
| Nerve damage or limb loss | Loss of function until appropriate restoration |

Dismemberment and paralysis are high-risk targets. Never strand a surviving player with irreversible disability. NPC consequences may persist subject to quest protection.

## 4. Recovery, exertion and mastery

Stabilization prevents deterioration. Repair restores function. A potion may stop bleeding while a splint supports a fractured leg. Medicine, rest and alchemy can bridge the journey to a healer. Restoration scales from wound closure to bone, organ and limb repair. Temples and specialists provide treatment. Test a stranded, penniless noncaster with impaired movement. Provide an accessible recovery route such as rescue before enabling incapacitating injuries.

Immediate stamina recovers during disengagement. Local fatigue accumulates in the shield shoulder, weapon arm or legs. Daily exhaustion reduces available capacity. Load, blood loss, rest and repeated training influence all three. Conditioning improves efficiency with familiar equipment. **Survival stops at hunger, thirst and sleep** with ordinary food, drink, rest and progressive performance penalties. No separate nutrition, spoilage, camping, hygiene, temperature or disease simulation.

Strength informs leverage and grappling. Agility affects control and balance, Endurance sustains exertion and Speed supports repositioning. Intelligence supports learning and magical capacity, Willpower supports concentration and pain tolerance, and Personality influences intimidation and negotiation. Keep Luck out of physical hit confirmation. Practice should improve edge control, recovery, deception and stamina economy. Test training for advanced binds, counter-grappling, alternative grips, dual wielding and mounted techniques.

## 5. Opponents and defeat

NPCs perceive through sight, sound and observed events with reaction delays and obstruction. Never read input, hidden wounds or exact stamina. A novice may panic. A veteran can notice repeated attacks, maintain reach, bait a parry, switch tools or protect a wounded side. A trained group can flank, alternate pressure, coordinate missiles, avoid friendly hits and evacuate wounded allies.

Weigh fear, courage, pain, reputation, numbers, escape routes, loyalty and witnessed losses. Allow retreat, negotiation, surrender, feigned death, calls for help or desperate aggression. Remember witnessed mercy or betrayal across encounters. Test what a witness knows against what an absent ally knows.

Separate death from unconsciousness. A survivor may wake robbed, be arrested, receive aid or deteriorate while unattended. Allow surrender, playing dead and companion stabilization. Catastrophic death normally reloads. Protect quest-critical actors from unscripted mortality and progression-blocking impairments. Respect changes to essential status and scripted deaths. Verify escorts, duels, Arena rules, transformations, arrests, bosses and both official expansions.

## 6. Magic and creatures

Support directed casting, sustained concentration, counterspells, clashes and combinations. Injured hands, impaired breathing, pain and fatigue can disrupt applicable gestures or verbal casting. Skilled casters compensate. Preserve a recovery route when casting fails.

- Fire heats equipment and can ignite surfaces. Frost impairs movement and can alter footing. Wetness can amplify shock. These are local spell interactions, outside general survival simulation.
- Shock may interrupt grip. Poison impairs function over time. Absorption drains capacity. Telekinesis affects objects, weapons and balance.
- Wards intercept threats. Feather and Burden change effective load. Fortification changes leverage. Illusion changes perception and morale. Restoration repairs anatomy.

Reuse body plans, then define species exceptions. Wolves depend on legs, jaws and pack behavior. Bears rely on mass. Minotaurs can lose support during a charge. Trolls regenerate. Skeletons lose structural support without bleeding. Zombies may keep grappling despite severe injury. Ghosts require appropriate contact. Vampires can recover by feeding. Dremora, Daedroths and elemental atronachs need distinct resilience, scale or elemental rules.

A bestiary records discoveries from reading, hunters, guilds, experimentation and examining remains. Knowledge suggests tactics instead of granting an invisible damage bonus.

## 7. Being in the body

Show legs, torso, equipment, wounds and matching shadows. Keep perceived blade paths consistent across perspectives. Stabilize the camera independently of head animation. Support freelook, adjustable field of view, reduced motion and configurable helmet occlusion. Visors can trade visibility and sound clarity for protection. Explore wiping blood, raising a visor, inspecting equipment, sheathing, drinking and applying treatment in view.

Layer locomotion, combat, foot placement, posture, injuries, impact reaction and secondary motion. Prefer procedural adjustments to vanilla motion. Investigate active recovery steps, bracing falls, reaching for support and rising under load. Use authored assets where needed. Never let a camera effect substitute for an actual impairment.

Convey condition through breathing, gait, trembling, posture and sound. Offer accessible alternatives to blur, flashes and camera motion. Default to no floating numbers, hit markers or enemy health bars. Provide contextual stamina, optional directional cues and crosshair. A parchment-style inspection view shows sided wounds, severity, bleeding, exhaustion and available treatments. Support a physical map, compass, landmarks, journal directions and optional markers.

## 8. What you carry

Belt supplies, scabbards and quivers are fastest. Pouches take a moment. Pack storage is slower. Saddlebags require proximity. Balance mass, bulk, distribution, noise and access time. Dropping a pack before combat should improve movement and leave its contents recoverable at the drop site.

The world continues during inventory use, with configurable slowdown for accessibility. Drawing, drinking, treating wounds and equipping armor take time and available hands. Define the exact consumption point so interruption never duplicates an item. Inspect gear before taking it, retrieve embedded projectiles and handle bulky objects or bodies physically. Compare grid and categorized layouts before committing.
