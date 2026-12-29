# What the original gets wrong

Each of the game's functions had to be understood before it could be written in C ([the port](port.md)). On the way a good number of mistakes turned up that have been in *Special Forces* since June 2000. **The port makes them all the same.** It is compared with the original word by word, and it has to do what that does.

So this is no list of things that are broken in OpenMKSF. It is one of the original, for whoever is curious, and a start for whoever wants to mend something as an option. Behind each point is the function in [`port/`](../port/) where it can be seen. "Meant to" is a guess from the code: nobody of us knows what Midway meant.

## Fights

- **A punch can hit the wrong one.** Whoever a blow is meant for was to come first. But the game asks a variable for that which it never sets. With a weapon in the hand that happens to work out. With bare hands it does not: of two enemies side by side a punch, a kick or a catch can take the other one, whoever is first on the list. `limb_meets`
- **Nobody dashes, and fighters are never pushed apart.** Three functions ask whether the player is in a certain passage of the Warehouse, but forget the brackets behind `player_in_passage`. So they do not call it, they only ask whether there is such a function. There always is. `cue_dash`, `cue_slide_back`, `characters_push_apart_process`
- **He turns to those who lie on the floor**, however far away, if nobody else is near and he can see them. `target_find`
- **L1 keeps him on his feet.** While he looks through his own eyes a blow is not to make him stagger. That goes by L1, whatever button is set for looking. `blow_lands`
- **A shotgun asks the wrong one** whether he is in a kombo: the player, not the victim. `shooting.c`
- **One of four, always the same.** A reaction was to have one of four animations by chance. The game draws the number and then takes the first. `move_reaction_41`
- **Armor counts oddly against his charge and the shock wave:** 2 is as good as none, 3 as 1. `charge_process`, `wave_hurts`
- **Three of four rings.** The last ring of the shock wave gets the age 0, and with that it never begins. The same goes for one of five fireballs. `shock_wave_start`, `fireballs_throw`
- **A blast right beside somebody**, with the same z, turns him the wrong way round. `character_hit_by_blast`
- **Catching a ledge in a fall** takes Cross, and R2 with Square, in the same tick. In the next one he lets go again. `character_move`
- **Fire on Jax lasts longer if he runs**, and the flames drift the wrong way. `character_burns`

## Weapons

- **The sniper rifle's blind spot.** To find a head in the sight, the game goes through all enemies. If one of them is alive, in plain view of the camera's place, but behind Jax, it stops there. The heads of all who follow on the list are safe. `look_at_head`
- **No per cent sign.** The number for the zoom was to end in one, but the text is written in a way that shows nothing. `gun_sight.c`
- **Only the first rocket in the air has a light**, and the blood of a shot has nowhere to fly: its length is 0. `shooting.c`
- **The glint of a thrown blade** lacks a wedge on one side, since its corners are in the wrong order. `blade_glint_process`
- **A weapon that somebody drops** was to fly away from the player. The game works out that way, and then clears it. It falls twice in each frame, and from the wrong height if he had not drawn it. `weapon_falls_process`
- **HEAD SHOT** and the ammunition were to be shown. The code is there, but it asks for the bit for bare hands, which is always set. `fight_display_draw`

## Enemies

- **Detours.** An enemy looks for a way through the cells of a floor plan. If he finds a shorter way to the cell that is best at the moment, he forgets all others that are still open. He may take a detour then, or stand for 100 frames. `way_search_process`
- **A wall that nobody sees.** The last row of cells before a goal is not looked at, so a wall there may not count. `line_is_blocked`
- **The wrong height.** When the straight line is blocked, he tries it round a corner, on two sides. For the second one the game forgets the height, and may look at the plan of another storey. The port takes his own. `alert_follows`
- **Side steps on the way back to his post** go as if he looked along one axis: two functions are given an answer, yes or no, where a direction belongs. `alert_returns`
- **Unarmed enemies who are shot from afar** were to do a special move at once. The count that is asked is 1 already, so those in good health never do. `enemy_takes_hit`

## Bosses

- **No Face, Jarek and Tremor** run to the place that is farthest off the player's direction, but forget that a circle has no end. Sometimes that is right beside it. `no_face_choose_place`, `jarek_choose_place`
- **Tasia's orb** does not follow the player before it has turned at a border once. `tasia.c`
- **Whoever is shot at before he has begun** has no target yet, and throws at what lies at address 0: the middle of the level. `bosses.h` has more on that.
- **Jarek's blades** have a light, until one of them has hit. Then the next have none until one misses. `jarek_blade_process`
- **No Face's answer to a grab** never says which blow it is. By chance it is always the same one, and that goes through a guard. `attacks_and_deaths.c`

## In the levels

- **The bridges of Sewer 3 and the lift of the Tunnels get louder the farther away he is.** The Gateway has it the right way round. `louder_farther_away`
- **The fire alarm** uses up its own trigger twice, and not that of the security doors. Whoever begins again at that checkpoint finds them open, and can open them further. `fire_alarm_process`
- **The dragon's purple eye** leaves the amethyst on its altar. `level_triggers.c`
- **Walls that lean:** what flies ends 45 units too high at them. `walls_and_floors.c`

## What one sees

- **Smoke, blood and all else that faces the camera** comes out a quarter too low. `world_texture_draw`
- **Things that break.** For the chunks of each face the game goes on by 40 bytes, but a face has 56. So only those of the first one start in the right place. They bounce as they land, too, but are gone in the next turn. `fixture_shatter`, `chunk_lands`
- **The camera** eases in and out in the same way whatever the level says, and in a fight its distance goes by the last enemy on the list, not by the farthest. `camera_watch_fight`
- **Faces near the camera.** To leave out a face with a corner too close, the game asks a register that is never below 0. It seems to have meant the GTE's flags. So such faces are drawn, too. `level_drawing.c`
- **A movie that is missing** leaves the picture 320 wide. `movie_play`

## Menus and texts

- **OPTIONS in the very last frame** before the demo begins a new game. `title_process`
- **After the last level** a player with all eight slots in use has to delete a game, though none is saved then. `save_look`
- **A loaded game** begins with 5000 health. For a beginner that is all of it, for others less. `saved_games.c`
- **Choosing in the options menu** plays its sound twice. `options_run`
- **Triangle on the page of items** only goes back if no other button is pressed in the same frame. `inventory_screen.c`
- **Letters that a font lacks** appear as another letter. `text_fonts.c` says which.

## Sound

- **All music is a little fast:** the driver asks for 120 ticks in a second and gets 122, since a step of the timer is a little shorter than the game takes it to be. `sound_timer_length`
- **After a pause** only the notes of music sound again, and from their beginning. Effects that were cut off stay silent. `chip_voices.c`
- **A sound with a place** that was to vary in volume loses its reverb, and comes out a little higher instead. `play_volume_varied`

## What is there and never happens

- **A second player's buttons.** Ten functions wait for them, but the game asks for a controller that would be in a multitap, not for the one in the second port. `controllers_read`
- **Moves that nobody makes:** three throws, a hold with the legs, a catch with the other hand, four special moves. No row of the table of moves leads there.
- **Blood from Jax's own fists and feet.** Nothing starts it. If something did, only the last of twelve drops would fall as it should. `wounds_drip_process`
- **Hints from Sonya, a page for a new experience level, the older ways to fight, cheats for one level:** all there, called by nothing. The headers name them, and `GONE` marks those that the port leaves out.

## Where the port knows better

In a few places the original's answer is whatever lay in memory before. C cannot know that, and has something sensible there. Such places say `UNSET` or have a comment.

- **Halving a line.** To see whether a wall stands between two points, the game halves the line, and halves the halves. How often it may do that it reads from a place that belongs to whoever has called it. Ours halves nine times at most. In one of 22 looks that were followed, the original would have stopped at once and seen no wall. `walls_on_line_halved`
- **A light's first frame.** A new light does not say at first how far it reaches. In ours it is dark for that frame. `moving_light_new`
- **Pointers that lead nowhere.** Some functions follow them all the same, into the first bytes of the console's memory. Ours ask first, or take the 0 that is there.
