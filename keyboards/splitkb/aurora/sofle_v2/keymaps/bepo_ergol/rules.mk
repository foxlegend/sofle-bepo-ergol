# Typing: from a key press to the computer.
SRC += translator.c characters.c layouts.c host_layouts.c dead_keys.c character_sender.c typing_method.c replacements.c
SRC += host_locks.c editing_keys.c setting_keys.c auto_repeat.c thumb_shift.c thumb_altgr.c custom_keycodes.c user_settings.c

# Help: what each key does now, shared by both halves, the lights and the screens.
SRC += status_sync.c legends.c key_views.c layout_wave.c lights.c
SRC += screen.c canvas.c font.c pixel_math.c typing_activity.c cheat_sheet.c layout_banner.c
SRC += scenes/scene.c scenes/sky.c scenes/aurora.c scenes/garden.c scenes/fireflies.c scenes/galaxy.c

# Lets the keyboard exchange Ctrl and Command on a Mac, see arrange_modifiers() in translator.c.
MAGIC_ENABLE = yes

# Liatris controller (RP2040) in place of the Pro Micro.
CONVERT_TO = liatris
