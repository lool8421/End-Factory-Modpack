execute as @e[type=alexsmobs:void_worm] run function endfactory:void_worm_bossfight/resistance
execute as @e[type=alexsmobs:void_worm_part] run function endfactory:void_worm_bossfight/resistance

execute as @e[type=thevoidcult:volatile_portal_matter,tag=!ef_prepared] at @s if entity @e[type=#endfactory:void_worm_body,distance=..16] run function endfactory:void_worm_bossfight/vpm-prepare
execute as @e[type=marker,tag=ef_vpm_bomb] at @s unless entity @e[type=thevoidcult:volatile_portal_matter,distance=..0.1] run function endfactory:void_worm_bossfight/vpm-marker-explosion
