D = '.'
def R(*p):
    s = ''.join(p)
    assert len(s) == 16, (s, len(s))
    return s
E = R(D * 16)

player_top = [E, E,
    R(D*5, 'o'*6, D*5),
    R(D*4, 'o', 'c'*6, 'o', D*4),
    R(D*3, 'o', 'c'*8, 'o', D*3),
    R(D*3, 'oc', 's'*6, 'co', D*3),
    R(D*3, 'ocsessesco', D*3),
    R(D*3, 'oc', 's'*6, 'co', D*3),
    R(D*3, 'o', 'c'*8, 'o', D*3),
    R(D*2, 'o', 'c'*10, 'o', D*2),
    R(D*2, 'occ', 'b'*6, 'cco', D*2),
    R(D*2, 'o', 'c'*10, 'o', D*2),
    R(D*3, 'o', 'C'*8, 'o', D*3),
    R(D*4, 'o', 'C'*6, 'o', D*4)]
PLAYER_A = player_top + [R(D*4, 'obb', D*2, 'bbo', D*4), R(D*4, 'ooo', D*2, 'ooo', D*4)]
PLAYER_B = player_top + [R(D*5, 'obbbbo', D*5), R(D*5, 'oooooo', D*5)]

skel_top = [E, E,
    R(D*4, 'o'*8, D*4),
    R(D*3, 'o', 'w'*8, 'o', D*3),
    R(D*3, 'o', 'w'*8, 'o', D*3),
    R(D*3, 'oworwwrowo', D*3),
    R(D*3, 'o', 'w'*8, 'o', D*3),
    R(D*4, 'o', 'wgwgwg', 'o', D*4),
    R(D*3, 'o', 'wwgwwgww', 'o', D*3),
    R(D*3, 'o', 'gwgwwgwg', 'o', D*3),
    R(D*4, 'o', 'gwwwwg', 'o', D*4),
    R(D*5, 'o', 'wgwg', 'o', D*5)]
leg_a = R(D*5, 'ow', D*2, 'wo', D*5)
leg_b = R(D*6, 'owwo', D*6)
SKEL_A = skel_top + [leg_a, leg_a, leg_a, R(D*4, 'oww', D*2, 'wwo', D*4)]
SKEL_B = skel_top + [leg_b, leg_b, leg_b, R(D*5, 'owwwwo', D*5)]

KEY = [E]*5 + [
    R(D*6, 'oooo', D*6),
    R(D*5, 'oyyyyo', D*5),
    R(D*5, 'oyooyo', D*5),
    R(D*5, 'oyyyyo', D*5),
    R(D*6, 'oyYo', D*6),
    R(D*6, 'oyYo', D*6),
    R(D*6, 'oyYyyo', D*4),
    R(D*6, 'oyYo', D*6),
    R(D*6, 'oyyyyo', D*4),
    R(D*6, 'oooooo', D*4),
    E]

def torch(shift):
    def r(n, s):  # flame rows, shift moves the flame one px
        return R(D*(n + shift), s, D*(16 - n - shift - len(s)))
    return [E]*4 + [
        r(7, 'c'), r(6, 'cwc'), r(5, 'cCwCc'), r(5, 'CcwcC'), r(6, 'CcC'),
        R(D*5, 'oiiio', D*6), R(D*6, 'iii', D*7), R(D*7, 'i', D*8), R(D*7, 'i', D*8)] + [E]*3
TORCH_A = torch(0)
TORCH_B = torch(1)

def heart(fill):
    rows = [".ooo.ooo.", "ohrrorrro", "orrrrrrro", "orrrrrrro", ".orrrrro.", "..orrro..", "...oro...", "....o...."]
    out = []
    for r in rows:
        r = r.replace('r', fill).replace('h', fill if fill == 'd' else 'h')
        out.append(r + D*7)
    return out + [E]*8
HEART = heart('r')
HEART_EMPTY = heart('d')

def exit_rows(locked):
    rows = [R('o'*16), R('o', 'S'*14, 'o'), R('oS', 'k'*12, 'So'), R('oS', 'k'*12, 'So'),
            R('oS', 'kkk', 'a'*6, 'kkk', 'So'), R('oS', 'kkk', 'A'*6, 'kkk', 'So'),
            R('oS', 'kk', 'a'*8, 'kk', 'So'), R('oS', 'kk', 'A'*8, 'kk', 'So'),
            R('oS', 'k', 'a'*10, 'k', 'So'), R('oS', 'k', 'A'*10, 'k', 'So'),
            R('oS', 'a'*12, 'So'), R('oS', 'A'*12, 'So'), R('oS', 'a'*12, 'So'), R('oS', 'A'*12, 'So'),
            R('o', 'S'*14, 'o'), R('o'*16)]
    if locked:
        for i in range(2, 14):
            inner = 'ik' * 6
            if i in (7, 8):
                inner = 'ikikik' + 'RR' + 'ikik'
            rows[i] = R('oS', inner, 'So')
    return rows
EXIT_OPEN = exit_rows(False)
EXIT_LOCKED = exit_rows(True)

sprites = [('PLAYER_A', PLAYER_A), ('PLAYER_B', PLAYER_B), ('SKEL_A', SKEL_A), ('SKEL_B', SKEL_B),
           ('KEY', KEY), ('TORCH_A', TORCH_A), ('TORCH_B', TORCH_B), ('HEART', HEART),
           ('HEART_EMPTY', HEART_EMPTY), ('EXIT_LOCKED', EXIT_LOCKED), ('EXIT_OPEN', EXIT_OPEN)]
for n, s in sprites:
    assert len(s) == 16, (n, len(s))
    for r in s:
        assert len(r) == 16, (n, r)

with open('src/ui/art_sprites.h', 'w') as f:
    f.write('/* Generated pixel art: 16x16 character maps. Letters map to colours in art.c (pal()). */\n')
    f.write('#ifndef ART_SPRITES_H\n#define ART_SPRITES_H\n\n')
    for n, s in sprites:
        f.write('static const char *const SPR_DATA_%s[16] = {\n' % n)
        for r in s:
            f.write('    "%s",\n' % r)
        f.write('};\n\n')
    f.write('#endif\n')

# preview
try:
    from PIL import Image
    pal = {'o': (16,12,28), 'c': (72,196,222), 'C': (34,124,152), 's': (240,200,160), 'e': (24,16,32),
           'b': (110,74,46), 'w': (232,228,212), 'g': (150,156,170), 'r': (220,60,70), 'd': (58,42,62),
           'h': (255,170,170), 'y': (245,196,56), 'Y': (190,138,30), 'i': (62,68,86), 'S': (74,74,98),
           'k': (6,6,12), 'a': (27,90,112), 'A': (42,127,153), 'R': (230,70,60)}
    scale = 8
    img = Image.new('RGB', (len(sprites) * 16 * scale, 16 * scale), (44, 44, 62))
    for si, (n, s) in enumerate(sprites):
        for y, row in enumerate(s):
            for x, ch in enumerate(row):
                if ch in pal:
                    for dy in range(scale):
                        for dx in range(scale):
                            img.putpixel(((si * 16 + x) * scale + dx, y * scale + dy), pal[ch])
    img.save('sprite_preview.png')
    print('preview saved')
except ImportError:
    print('PIL not available')
print('ok')
