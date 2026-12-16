execute store result score amp ef_var run data get entity @s active_effects[{id:"thevoidcult:distortion"}].amplifier
execute store result score dur ef_var run data get entity @s active_effects[{id:"thevoidcult:distortion"}].duration

#special case if it gives a false 0
execute unless data entity @s active_effects[{id:"thevoidcult:distortion"}] run scoreboard players set amp ef_var -1
execute unless data entity @s active_effects[{id:"thevoidcult:distortion"}] run scoreboard players set dur ef_var 0

#create an effect tag if it doesn't exist
execute if score amp ef_var matches -1 run effect give @s thevoidcult:distortion 1 0

#add 1 level and 10s, capped at level 5 and 60s
scoreboard players add amp ef_var 1
scoreboard players add dur ef_var 200
execute if score amp ef_var matches 4.. run scoreboard players set amp ef_var 4
execute if score dur ef_var matches 1200.. run scoreboard players set dur ef_var 1200

execute store result entity @s active_effects[{id:"thevoidcult:distortion"}].amplifier byte 1 run scoreboard players get amp ef_var
execute store result entity @s active_effects[{id:"thevoidcult:distortion"}].duration int 1 run scoreboard players get dur ef_var

damage @s 2 minecraft:magic