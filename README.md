# user guide

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): 26 more chapters for the user guide built into the unit.

The OP-1 Field has a guide on `shift` + `help`, but it holds only a short introduction. This pack adds the rest, with the same look and the same keys. The introduction stays the first chapter.

| A chapter | A page |
|---|---|
| ![The title of the chapter SYNTH ENGINES 1](docs/images/chapter.png) | ![The amp engine: what each of the four knobs does](docs/images/page.png) |

*Captured in the op1emu emulator.*

## Use

`shift` + `help` opens the guide.

| Key | Does |
|---|---|
| `T1` / `T4` | Previous / next chapter |
| `T2` / `T3` | Page down / page up |
| Orange knob | Scroll |

`T4` at the end of the last chapter leaves the guide.

## Chapters

Contents, hardware, power and care, keys and knobs, sounds, synth mode, synth engines (two chapters), synth sampler, envelope, effects, lfo, drum mode, tape, tape editing, tape tricks, mixer, sequencers, tempo and sync, input, output, com and midi, settings, computer, service, midi reference.

The text is in English and in our own words. It is not a copy of Teenage Engineering's guide, which stays the reference: [teenage.engineering/guides](https://teenage.engineering/guides/op-1). Warranty and compliance are not covered.

## Install

The pack needs open-field's base 41 or later (`base.pack`).

1. Copy [`out/user-guide.pack`](out/user-guide.pack) into `user/pk/`. If `user guide.pack` is already there, remove it.
2. Restart the unit.

If the unit does not start, hold `help` at boot to disable all packs, then delete the file.

## State

**Version 3, 30 December 2026. Validated on a real OP-1 Field**, after tests in the [op1emu](https://github.com/atticusmas/op1emu) emulator.

- Version 3: the chapter titles have the look of the unit's own title, USER GUIDE.
- Version 2: the unit no longer stops when the guide is opened again after leaving it with `T4`.

Less certain in the text: the knobs of the cwo effect, the gray knob of the hold sequencer, the ochre and gray knobs of the string engine. Corrections are welcome: the whole text is in [`guide.txt`](examples/user-guide/guide.txt).

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md). The letters and the pictures of keys are taken on the unit, from its own guide pages, and the titles are drawn there with its own font: the pack holds no picture and no text of Teenage Engineering.

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/user-guide/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/user-guide/profile.json --all
python3 -I tools/pack_build.py card \
    --recipe examples/user-guide/recipe.json \
    --out examples/user-guide/user_guide_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/user-guide/recipe.json \
    --profile examples/user-guide/profile.json \
    --out out/user-guide.pack
```

After a change in `guide.txt`, run this first. It needs Pillow, NumPy, the font named below as a TTF file, and the folder `content` of your own unit's disk (read for the widths and the kerning of its font):

```bash
python3 examples/user-guide/gen.py examples/user-guide/glyphs.json roboto-light.ttf path/to/content
```

Built with open-field commit `c871d99` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.

## Font

The few letters missing from the unit's pages use Roboto Light, under the [SIL Open Font License 1.1](https://openfontlicense.org): Copyright 2011 The Roboto Project Authors.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field). Roboto keeps its own license, the SIL Open Font License 1.1.
