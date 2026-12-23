#run void worm functions only when it's alive
execute if entity @e[type=alexsmobs:void_worm] run function endfactory:void_worm_bossfight/void_worm_tick

#making guardian of gaia disable flight for the duration of the bossfight
execute as @e[type=botania:doppleganger] at @s run effect give @a[distance=..30] dragonsurvival:broken_wings 2 0 true

#not letting people depart too far away from the spawn island
#execute in minecraft:the_end positioned 445000 100 0 if entity @a[distance=50000..] run function endfactory:pull-to-island
