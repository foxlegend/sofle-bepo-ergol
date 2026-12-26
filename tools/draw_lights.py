# SPDX-License-Identifier: GPL-2.0-or-later
"""Draws the keyboard with its lights and screens. Run it with: python3 -m tools.draw_lights

Colors and pictures come from the real firmware, through the display simulator. Only the legends
of the keys are added here, as the real keycaps are blank. Everything is drawn in both languages.
"""

from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass

from PIL import Image, ImageDraw, ImageFont

from tools.common import svg
from tools.common.firmware_layouts import ALTGR, BEPO, ERGOL, PLAIN, SHIFTED, STAR, firmware_layout
from tools.common.keymap_file import DISABLED, TRANSPARENT, character_keys, find_key, keycode_of, layers, physical_keys
from tools.common.labels import LANGUAGES, SPACE_NAMES, label_of
from tools.common.paths import IMAGES
from tools.common.simulator import press, release, snapshots, tap, wait

UNIT = 62  # pixels per key
SCREEN_SCALE = 3
SCREEN_WIDTH, SCREEN_HEIGHT = 32, 128  # pixels of the real screens
SCENE_HEIGHT = 490

LEFT_KEYS_X = 150
RIGHT_KEYS_X = LEFT_KEYS_X + 6.9 * UNIT + 30
RIGHT_SCREEN_X = LEFT_KEYS_X + 13.9 * UNIT + 60
SCENE_WIDTH = int(RIGHT_SCREEN_X + 140)
RIGHT_HALF_KEYS = 9.5  # x of the first key of the right half, in key widths

BACKGROUND, CASE, KEY_OFF = "#0b0c0f", "#16181d", "#24272e"
SCREEN_COLOR = "#dff4ff"
FIRST_LEDS = (0, 35)  # an underglow LED of each half
FULL_BRIGHTNESS = 128  # brightness given by the simulator

NAVIGATION, NUMBERS, ALTGR_KEY, THUMB_SHIFT = "THUMB_BACKSPACE", "THUMB_ENTER", "KC_RALT", "THUMB_SHIFT"

FRAME_TIME = 40  # ms: the screens draw 25 pictures per second


def key_leds():
    """Returns {(row, column): number of the LED under the key}: 6 underglow LEDs, then the keys."""
    leds = {}
    for first_row, first_led in ((0, 6), (5, 41)):
        for row in range(5):
            for column in range(6):
                is_encoder = row == 4 and column == 0
                if not is_encoder:
                    leds[first_row + row, column] = first_led + row * 6 + column - (row == 4)
    return leds


# ----------------------------------------------------------------------------------------------
# Drawing one moment
# ----------------------------------------------------------------------------------------------


@dataclass(frozen=True)
class Moment:
    """What the keyboard looks like at a given time."""

    leds: tuple
    screens: tuple  # left, right


def film(script):
    """Runs a script on both halves, and returns a Moment per snapshot."""
    left, right = snapshots(script), snapshots(script, RIGHT_HALF=1)
    return [Moment(a.leds, (a.screen, b.screen)) for a, b in zip(left, right, strict=True)]


def display_color(color):
    """Converts the power of an LED to the color the eye sees."""
    return "#" + "".join(f"{min(255, int(255 * (value / FULL_BRIGHTNESS) ** 0.55)):02x}" for value in color)


def draw_screen(screen, x, y):
    """Draws one of the two screens."""
    scale = SCREEN_SCALE
    frame = {"radius": 8, "fill": "#000", "stroke": "#555", "stroke_width": 2}
    drawing = svg.rectangle(x - 8, y - 8, SCREEN_WIDTH * scale + 16, SCREEN_HEIGHT * scale + 16, **frame)
    pixels = "".join(
        f"M{x + i % SCREEN_WIDTH * scale:.0f} {y + (i // SCREEN_WIDTH * 8 + bit) * scale:.0f}h{scale}v{scale}h-{scale}z"
        for i, byte in enumerate(screen)
        for bit in range(8)
        if byte >> bit & 1
    )
    return drawing + f'<path d="{pixels}" fill="{SCREEN_COLOR}"/>'


def legend_size(legend):
    """Chooses the size of a legend from its length."""
    longest = max(map(len, legend.split("\n")))
    return 24 if longest <= 2 else 16 if longest <= 4 else 12


def draw_key(key, color, legend, y):
    """Draws a key, lit by its LED."""
    x = (LEFT_KEYS_X + key.x * UNIT) if key.is_left else (RIGHT_KEYS_X + (key.x - RIGHT_HALF_KEYS) * UNIT)
    top, height = y + key.y * UNIT, key.height * UNIT
    is_lit = any(color)
    fill = display_color(color) if is_lit else KEY_OFF
    red, green, blue = (int(fill[i : i + 2], 16) for i in (1, 3, 5))
    is_bright = red * 0.3 + green * 0.59 + blue * 0.11 > 110
    ink = "#111" if is_bright else "#fff" if is_lit else "#6b7280"
    frame = {"radius": 9, "fill": fill, "stroke": "#30343c", "stroke_width": 1}
    drawing = svg.rectangle(x + 3, top + 3, UNIT - 6, height - 6, **frame)
    return drawing + svg.centered_text(x + UNIT / 2, top + height / 2, legend, legend_size(legend), ink)


def draw_moment(moment, title, legends, y=20):
    """Draws the whole keyboard under a title. `legends` lists what to write on the 60 keys."""
    drawing = svg.text(20, y + 30, title, 30, "#fff", weight=700, anchor="start")
    y += 60
    for x, led in zip((LEFT_KEYS_X, RIGHT_KEYS_X), FIRST_LEDS, strict=True):
        glow = {"radius": 24, "fill": CASE, "stroke": display_color(moment.leds[led]), "stroke_width": 7}
        drawing += svg.rectangle(x - 14, y - 14, 7 * UNIT + 22, 5.75 * UNIT + 30, **glow)
    leds = key_leds()
    for key, legend in zip(physical_keys(), legends, strict=True):
        if (key.row, key.column) in leds:
            drawing += draw_key(key, moment.leds[leds[key.row, key.column]], legend, y)
    return drawing + draw_screen(moment.screens[0], 28, y) + draw_screen(moment.screens[1], RIGHT_SCREEN_X, y)


# ----------------------------------------------------------------------------------------------
# What is written on the keys
# ----------------------------------------------------------------------------------------------


def character_legend(symbols, level):
    """Returns what a key types at a level. Small letters are shown as capitals, as on keycaps."""
    symbol = symbols[level]
    if not symbol or symbol.text in SPACE_NAMES or symbol.text == " ":
        return ""
    is_letter = level == PLAIN and symbol.text.isalpha() and not symbol.dead_key
    return symbol.text.upper() if is_letter else symbol.text


def base_legends(language, layout=BEPO, level=PLAIN):
    """Returns the legends of a base layer."""
    names = layers()[("BEPO", "ERGOL")[layout]]
    symbols = [firmware_layout(layout).get(keycode_of(name)) if keycode_of(name) else None for name in names]
    return [
        label_of(name, language) or (character_legend(levels, level) if levels else "")
        for name, levels in zip(names, symbols, strict=True)
    ]


def layer_legends(language, layer):
    """Returns the legends of a layer above bépo."""
    names = zip(layers()[layer], base_legends(language), strict=True)
    return [
        base if name == TRANSPARENT else "" if name == DISABLED else label_of(name, language) or ""
        for name, base in names
    ]


def circumflex_legends(language):
    """Returns the legends after ^ in bépo: each vowel shows its accent."""
    accented = {"A": "Â", "E": "Ê", "I": "Î", "O": "Ô", "U": "Û"}
    return [accented.get(legend, legend) for legend in base_legends(language)]


# ----------------------------------------------------------------------------------------------
# Scripts
# ----------------------------------------------------------------------------------------------


def key(name, layer="BEPO"):
    """Returns a physical key, by its name in keymap.c."""
    return find_key(layer, name)


def bepo_key(letter):
    """Returns the physical key of a small letter in bépo."""
    keys = character_keys("BEPO")
    keycodes = (code for code, levels in firmware_layout(BEPO).items() if levels[PLAIN].text == letter)
    return next(keys[code] for code in keycodes if code in keys)


def setting(name):
    """Script: taps a key of the Settings layer."""
    opened = press(key(NAVIGATION)) + wait(260) + press(key(ALTGR_KEY))
    return opened + tap(key(name, "SETTINGS")) + release(key(ALTGR_KEY)) + release(key(NAVIGATION))


class Film:
    """Builds the script of an animation, and remembers what to write on each picture."""

    def __init__(self, picture_time):
        self.picture_time = picture_time
        self.script = ""
        self.captions = []

    def do(self, script):
        """Plays something without taking a picture."""
        self.script += script

    def shoot(self, count, caption):
        """Takes pictures at regular intervals."""
        for _ in range(count):
            self.script += wait(self.picture_time) + "S x\n"
            self.captions.append(caption)

    def moments(self):
        """Plays the script, and returns [(Moment, caption)]."""
        return list(zip(film(self.script), self.captions, strict=True))


def save_gif(path, pictures, duration, colors, palette_pictures):
    """Saves an animation. All pictures share a palette, taken from the most colorful ones."""
    width, height = pictures[0].size
    sample = Image.new("RGB", (width, height * len(palette_pictures)))
    for rank, index in enumerate(palette_pictures):
        sample.paste(pictures[index], (0, rank * height))
    palette = sample.quantize(colors)
    first, *others = [picture.quantize(palette=palette, dither=Image.Dither.NONE) for picture in pictures]
    first.save(path, save_all=True, append_images=others, duration=duration, loop=0)


# ----------------------------------------------------------------------------------------------
# The images
# ----------------------------------------------------------------------------------------------


def draw_sheet(path, script, rows):
    """Draws several moments one below the other. `rows` lists (title, legends)."""
    moments = film(script)
    height = SCENE_HEIGHT * len(rows) + 30
    drawing = "".join(
        draw_moment(moment, title, legends, 20 + SCENE_HEIGHT * rank)
        for rank, (moment, (title, legends)) in enumerate(zip(moments, rows, strict=True))
    )
    svg.render(svg.document(SCENE_WIDTH, height, BACKGROUND, drawing)).quantize(128).save(path, optimize=True)


def draw_bepo_lights(folder, language, say):
    """The lights while typing in bépo."""
    pause, shoot = wait(1200), "S x\n"
    script = pause + shoot
    script += tap(key(THUMB_SHIFT)) + pause + shoot + wait(2400)
    script += press(key(ALTGR_KEY)) + pause + shoot + release(key(ALTGR_KEY))
    script += tap(key("BP_DCIR")) + pause + shoot
    rows = [
        ("Bépo", base_legends(language)),
        (say("Shift", "Maj"), base_legends(language, level=SHIFTED)),
        ("AltGr", base_legends(language, level=ALTGR)),
        (say("^ waiting for a letter", "Accent ^ en attente"), circumflex_legends(language)),
    ]
    draw_sheet(folder / "lights-bepo.png", script, rows)


def draw_ergol_lights(folder, language, say):
    """The lights while typing in Ergo-L."""
    pause, shoot = wait(1200), "S x\n"
    script = setting("SET_LAYOUT_ERGOL") + wait(3000) + shoot
    script += tap(key("KC_O", "ERGOL")) + pause + shoot + tap(key("KC_SPC"))
    script += press(key(ALTGR_KEY)) + pause + shoot
    rows = [
        ("Ergo-L", base_legends(language, ERGOL)),
        (
            say("After ★: each key shows its accent", "Après ★ : chaque touche montre son accent"),
            base_legends(language, ERGOL, STAR),
        ),
        (say("AltGr held: symbols", "AltGr maintenue : les symboles"), base_legends(language, ERGOL, ALTGR)),
    ]
    draw_sheet(folder / "lights-ergol.png", script, rows)


def draw_layer_lights(folder, language, say):
    """The lights of the layers."""
    pause, shoot = wait(1200), "S x\n"
    script = pause + press(key(NAVIGATION)) + pause + shoot + release(key(NAVIGATION))
    script += press(key(NUMBERS)) + pause + shoot + release(key(NUMBERS))
    script += press(key(NAVIGATION)) + pause + press(key(ALTGR_KEY)) + pause + shoot
    rows = [
        ("Navigation", layer_legends(language, "NAVIGATION")),
        (say("Numbers", "Chiffres"), layer_legends(language, "NUMBERS")),
        (say("Settings", "Réglages"), layer_legends(language, "SETTINGS")),
    ]
    draw_sheet(folder / "lights-layers.png", script, rows)


def draw_keyboard_gif(path, movie, legends, *, width, duration, colors):
    """Draws an animation of the whole keyboard. `legends` maps each caption to the 60 legends."""

    def draw(shot):
        moment, caption = shot
        drawing = draw_moment(moment, caption, legends[caption])
        return svg.render(svg.document(SCENE_WIDTH, SCENE_HEIGHT + 10, BACKGROUND, drawing), width)

    with ThreadPoolExecutor(2) as executor:
        pictures = list(executor.map(draw, movie.moments()))
    last_of_each = sorted({caption: rank for rank, caption in enumerate(movie.captions)}.values())
    save_gif(path, pictures, duration, colors, last_of_each)


def draw_typing_gif(folder, language, say):
    """Someone types a word, a capital, an accent, then visits the layers."""
    base, shift = "Bépo", say("Thumb Shift", "Maj au pouce")
    accent = say("^ waiting: the possible letters pulse", "Accent ^ : les lettres possibles pulsent")
    navigation = say("Navigation: hold Backspace", "Navigation : Retour arrière maintenue")
    numbers = say("Numbers: hold Enter", "Chiffres : Entrée maintenue")
    symbols = say("Symbols: hold AltGr", "Symboles : AltGr maintenue")
    legends = {
        base: base_legends(language),
        shift: base_legends(language, level=SHIFTED),
        accent: circumflex_legends(language),
        navigation: layer_legends(language, "NAVIGATION"),
        numbers: layer_legends(language, "NUMBERS"),
        symbols: base_legends(language, level=ALTGR),
    }

    movie = Film(picture_time=80)

    def type_letters(letters, caption):
        for letter in letters:
            movie.do(press(bepo_key(letter)))
            movie.shoot(1, caption)
            movie.do(release(bepo_key(letter)))
            movie.shoot(1, caption)

    def hold(name, caption, body):
        movie.do(press(key(name)) + wait(240))
        movie.shoot(10, caption)
        body()
        movie.do(release(key(name)))
        movie.shoot(4, base)

    movie.do(wait(800))
    movie.shoot(4, base)
    type_letters("sofle", base)
    movie.do(tap(key(THUMB_SHIFT)))
    movie.shoot(12, shift)
    type_letters("b", shift)
    movie.shoot(3, base)
    movie.do(tap(key("BP_DCIR")))
    movie.shoot(14, accent)
    type_letters("e", accent)
    movie.shoot(3, base)
    hold(NAVIGATION, navigation, lambda: type_letters("t", navigation))
    hold(NUMBERS, numbers, lambda: type_letters("uie", numbers))
    hold(ALTGR_KEY, symbols, lambda: None)
    draw_keyboard_gif(folder / "demo.gif", movie, legends, width=1000, duration=110, colors=128)


def draw_layout_change_gif(folder, language, say):
    """The wave of light and the name of the layout, when it changes."""
    settings = say("Settings", "Réglages")
    legends = {
        "Bépo": base_legends(language),
        "Ergo-L": base_legends(language, ERGOL),
        settings: layer_legends(language, "SETTINGS"),
    }
    movie = Film(picture_time=FRAME_TIME)
    movie.do(wait(6000))
    movie.shoot(12, "Bépo")
    for name, caption in (("SET_LAYOUT_ERGOL", "Ergo-L"), ("SET_LAYOUT_BEPO", "Bépo")):
        movie.do(press(key(NAVIGATION)) + wait(240) + press(key(ALTGR_KEY)))
        movie.shoot(8, settings)
        movie.do(tap(key(name, "SETTINGS")) + release(key(ALTGR_KEY)) + release(key(NAVIGATION)))
        movie.shoot(70, caption)
    draw_keyboard_gif(folder / "layout-change.gif", movie, legends, width=720, duration=FRAME_TIME, colors=200)


def screen_image(screen, scale):
    """Converts a screen to a Pillow image."""
    image = Image.new("RGB", (SCREEN_WIDTH, SCREEN_HEIGHT), (4, 6, 9))
    for i, byte in enumerate(screen):
        for bit in range(8):
            if byte >> bit & 1:
                image.putpixel((i % SCREEN_WIDTH, i // SCREEN_WIDTH * 8 + bit), (214, 240, 255))
    return image.resize((SCREEN_WIDTH * scale, SCREEN_HEIGHT * scale), Image.Resampling.NEAREST)


def draw_scenes_gif(folder, language, say):
    """The four scenes side by side: at rest, then while typing."""
    scale, gap, margin, top = 3, 14, 22, 50
    pair_width = 2 * SCREEN_WIDTH * scale + gap
    width, height = 4 * pair_width + 5 * margin, SCREEN_HEIGHT * scale + top + 50
    font = "/usr/share/fonts/opentype/inter/Inter-SemiBold.otf"
    title_font, caption_font = ImageFont.truetype(font, 20), ImageFont.truetype(font, 17)
    titles = [say("Aurora", "Aurore"), say("Japanese garden", "Jardin japonais")]
    titles += [say("Fireflies", "Lucioles"), say("Milky Way", "Voie lactée")]
    at_rest, typing = say("At rest", "Au repos"), say("While typing", "Pendant la frappe")

    movies = []
    for scene in range(len(titles)):
        movie = Film(picture_time=FRAME_TIME)
        movie.do("".join(setting("SET_SCENE") for _ in range(scene)) + wait(3000))
        movie.shoot(40, at_rest)
        for letter in "letexteaccelereetledecorsuit":
            movie.do(tap(bepo_key(letter)))
            movie.shoot(3, typing)
        movie.shoot(50, at_rest)
        movies.append(movie.moments())

    pictures = []
    for shots in list(zip(*movies, strict=True))[::2]:
        picture = Image.new("RGB", (width, height), (30, 32, 38))
        drawing = ImageDraw.Draw(picture)
        drawing.text((width / 2, height - 22), shots[0][1], font=caption_font, fill=(170, 178, 192), anchor="mm")
        for rank, (moment, _) in enumerate(shots):
            x = margin + rank * (pair_width + margin)
            drawing.text((x + pair_width / 2, 24), titles[rank], font=title_font, fill=(240, 244, 250), anchor="mm")
            for side, screen in enumerate(moment.screens):
                left = x + side * (SCREEN_WIDTH * scale + gap)
                frame = (left - 5, top - 5, left + SCREEN_WIDTH * scale + 4, top + SCREEN_HEIGHT * scale + 4)
                drawing.rounded_rectangle(frame, 7, fill=(4, 6, 9), outline=(80, 86, 98))
                picture.paste(screen_image(screen, scale), (left, top))
        pictures.append(picture)
    save_gif(folder / "scenes.gif", pictures, 2 * FRAME_TIME, 24, [len(pictures) // 2])


DRAWINGS = (
    draw_bepo_lights,
    draw_ergol_lights,
    draw_layer_lights,
    draw_typing_gif,
    draw_layout_change_gif,
    draw_scenes_gif,
)


def main():
    """Draws every image in every language."""
    for language in LANGUAGES:
        folder = IMAGES / language
        folder.mkdir(parents=True, exist_ok=True)

        def say(english, french, language=language):
            return french if language == "fr" else english

        for draw in DRAWINGS:
            draw(folder, language, say)
            print(language, draw.__name__)


if __name__ == "__main__":
    main()
