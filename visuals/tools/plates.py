#!/usr/bin/env python3
"""Old printed plates into 1-bit pictures for a black screen (XL OS).
Flat print colours decide what is lit: a light area glows with its key lines dark; a dark area stays dark with its key
lines glowing (the trick of Return of the Obra Dinn's outlines). So the black screen reads as night, not as a negative.
  plates.py OUT_DIR TAROT_DIR HAECKEL_DIR"""
import sys
import numpy as np
from PIL import Image, ImageFilter

BLUE, GREY, RED, GREEN, YEL, WHITE = 'BSRGYW'


def classes(im):
    """key line mask, and each pixel's print colour with the key lines filled in from around"""
    a = np.asarray(im).astype(np.int16)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    v = a.max(2)
    line = v < 95
    big = im.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.MedianFilter(9))   # the lines' colour: their surroundings'
    c = np.asarray(big).astype(np.int16)
    m = np.where(line[..., None], c, a)
    r, g, b = m[..., 0], m[..., 1], m[..., 2]
    cls = np.full(line.shape, 'S')
    cls[(r > g + 45) & (r > b + 45)] = RED
    cls[(r > 190) & (g > 170) & (b < 150)] = YEL
    cls[(b > r + 18)] = BLUE
    cls[(g > r + 6) & (g > b + 25)] = GREEN
    cls[(m.min(2) > 212)] = WHITE
    cls[c.max(2) < 95] = 'K'                                      # solid black
    return line, cls


def plate(path, box, size, lit, keep=0.36, fine=0.36):
    """box: the cut, in the file's pixels. lit: print colours that glow. keep: how much of a
    pixel must be line to glow in a dark area; fine: how much to go dark in a lit one (lower: finer faces)"""
    im = Image.open(path).convert('RGB').crop(box)
    line, cls = classes(im)
    L = np.isin(cls, list(lit))
    on = np.where(L, ~line, line & (cls != 'K'))
    g = Image.fromarray((on * 255).astype(np.uint8)).resize(size, Image.BOX)
    lm = np.asarray(Image.fromarray((L * 255).astype(np.uint8)).resize(size, Image.BOX)) > 127
    g = np.asarray(g) / 255
    return np.where(lm, g > 1 - fine, g > keep)


def save(bits, path):
    Image.fromarray(np.where(bits, 0, 255).astype(np.uint8)).save(path)


def clean(b, n=5):
    """drop specks (print grain): lit or dark islands smaller than n pixels"""
    from scipy import ndimage as nd
    b = b.copy()
    for v in (True, False):
        lab, k = nd.label(b == v, np.ones((3, 3)))
        sz = nd.sum(b == v, lab, range(k + 1))
        b[(sz < n)[lab] & (b == v)] = not v
    return b
