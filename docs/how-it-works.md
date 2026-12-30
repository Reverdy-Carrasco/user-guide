# How it works

The firmware's guide screen already handles several chapters: turning, scrolling, fading, and loading the chapter shown with its two neighbours. The unit's disk only holds one chapter. The pack supplies the others.

## Places

Six places of OS 1.7.3 are changed, each checked by a checksum before the change.

| Place | What the pack does there |
|---|---|
| `0x8fc2bd48` | At the end of the guide's index, goes on with the lines of our chapters |
| `0x8fc2c56a` | Paints the pictures of our chapters; the unit's own go to the firmware |
| `0x8fc2c548` | Gives our pictures their place in the pack's working memory |
| `0x8fc2c4bc` | Leaves that memory alone when a chapter is let go |
| `0x8fc2c37a` | Lets the left column stand still and fade in every chapter, not only the first |
| `0x8c0b961c` | Loads the first chapter again when `T4` leaves the guide |

## Pictures

Nothing is stored as an image. A background job paints each page when its chapter comes near:

- letters are copied from the unit's own guide pages, at the places listed in `glyphs.json`;
- titles are drawn with the strokes of the unit's own font, `content/display/op_font_34.svg`, at the size and in the color of USER GUIDE;
- keys come from the same pages, with another label where needed;
- knobs are drawn.

## Memory

Three chapters at most are held at once, in 4.4 MB of working memory asked from the base. The firmware's own heap is not used for them.

## Two flaws of the firmware

They cannot show with a single chapter:

- a press of PREV or NEXT past either end stayed waiting, and undid a later one;
- leaving with `T4` went back to the first chapter without loading its pictures or its position, and the unit stopped at the next draw.
