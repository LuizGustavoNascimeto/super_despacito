---
name: Super despacito
description: The day as twenty-four hours, and each instant readable.
colors:
  faixa: "#1c2438"
  papel: "#f3efe4"
  folha: "#fbf8f1"
  tinta: "#1a1c16"
  tinta-hover: "#2c3126"
  ambar: "#e2a21a"
  marca: "#f6e7c4"
  linha: "#d9d1c2"
  mudo: "#3e3a32"
  erro: "#8e1e16"
typography:
  display:
    fontFamily: "Archivo Narrow, sans-serif"
    fontSize: "2rem"
    fontWeight: 700
    lineHeight: 1
    letterSpacing: "-0.03em"
  headline:
    fontFamily: "Archivo Narrow, sans-serif"
    fontSize: "1.75rem"
    fontWeight: 700
    lineHeight: 1.1
    letterSpacing: "-0.03em"
  title:
    fontFamily: "Archivo Narrow, sans-serif"
    fontSize: "1.25rem"
    fontWeight: 700
    letterSpacing: "-0.02em"
  body:
    fontFamily: "Atkinson Hyperlegible, sans-serif"
    fontSize: "18px"
    fontWeight: 400
    lineHeight: 1.4
  label:
    fontFamily: "Archivo Narrow, sans-serif"
    fontSize: "0.85rem"
    fontWeight: 500
rounded:
  ring: "4px"
  control: "8px"
  sheet: "12px"
  full: "50%"
spacing:
  micro: "4px"
  cell: "6px"
  tight: "8px"
  stack: "12px"
  group: "16px"
  section: "28px"
  inset: "32px"
components:
  button-apply:
    backgroundColor: "{colors.tinta}"
    textColor: "{colors.papel}"
    rounded: "{rounded.control}"
    padding: "10px 16px"
  button-apply-hover:
    backgroundColor: "{colors.tinta-hover}"
    textColor: "{colors.papel}"
    rounded: "{rounded.control}"
    padding: "10px 16px"
  input-date:
    backgroundColor: "{colors.papel}"
    textColor: "{colors.tinta}"
    rounded: "{rounded.control}"
    padding: "8px 10px"
  sheet:
    backgroundColor: "{colors.folha}"
    textColor: "{colors.tinta}"
    rounded: "{rounded.sheet}"
    padding: "22px 20px 18px"
  band:
    backgroundColor: "{colors.faixa}"
    textColor: "{colors.papel}"
    padding: "16px 32px"
  register-row:
    backgroundColor: "{colors.folha}"
    textColor: "{colors.tinta}"
    padding: "8px 4px"
  register-row-marked:
    backgroundColor: "{colors.marca}"
    textColor: "{colors.tinta}"
    padding: "8px 4px"
---

# Design System: Super despacito

## Overview

**Creative North Star: "O quadro de plantão"**

The day is a board of twenty-four hours. An hour with events lights in steps; an empty hour stays a numeral. This is a bench beside a live stream: warm paper, one indigo band, and a single amber that shows only where a pulse is visible.

The page is quiet and even. A full-width band, then two sheets in one column. The first sheet is the board. The second is the register: clocks grouped by day, narrowed by the same dates. It refuses a loose chart in a gray card and the costume of a serial monitor.

The latest occupied hour is not a special fill. Every occupied step is series amber; the latest one wears an indigo ring. Motion is a 180ms lamp tick and the same ease on the step height, both dropped when the reader prefers reduced motion.

**Key Characteristics:**

- Full-width indigo band: name on the left, lamp and connection on the right
- Twenty-four equal cells on one ink baseline, four amber steps
- Bench paper, a lighter sheet, a hairline, and one soft shadow
- Archivo Narrow on the board, Atkinson Hyperlegible on the instant
- Series amber only on the steps, the live lamp, the selection, and the caret

## Colors

Warm paper, an indigo structure, and one amber signal. The scheme is light.

### Primary

- **Plantão indigo** (#1c2438): The full-width band, the focus outline, the scrollbar thumb, and the outer ring on the latest occupied hour.

### Secondary

- **Series amber** (#e2a21a): The hour steps, the live lamp, text selection, the caret, and the accent color. Amber on the sheet is a fill (about 2.1:1), so it is never type.

### Neutral

- **Bench paper** (#f3efe4): The page, the date-field fill, and the scrollbar track.
- **Sheet** (#fbf8f1): The card surface, the sticky day header, and the inner gap of the recent-hour ring.
- **Ink** (#1a1c16): Text, the hour baseline, and the Aplicar button.
- **Pressed ink** (#2c3126): Aplicar on hover.
- **Hour mark** (#f6e7c4): The wash on register rows when that hour is selected. It does not recolor the cell.
- **Hairline** (#d9d1c2): The card border, the field border, and the rule between register rows.
- **Quiet ink** (#3e3a32): Field labels and the fractional seconds.
- **Fault ink** (#8e1e16): The alert under the filter. An empty register stays ordinary ink.

### Named Rules

**The Amber Limit Rule.** Series amber is the hour-step fill, the live lamp, the text selection, and the caret. It is not type, not a button, and not the band.

**The Band Rule.** The indigo band is full-bleed and holds the name on the left and the lamp with the connection on the right. The connection is not a card.

## Typography

**Display Font:** Archivo Narrow (sans-serif)
**Body Font:** Atkinson Hyperlegible (sans-serif)

Both faces are self-hosted. Archivo Narrow is the variable range 500–700. Atkinson Hyperlegible is 400 and 700. There is no third face.

**Character:** The narrow face is the board, including the hour numerals. The text face is what you read, including the clock. Hour numerals and the clock are tabular.

### Hierarchy

- **Display** (700, 2rem, line-height 1, tracking -0.03em): The name in the band.
- **Headline** (700, 1.75rem, line-height 1.1, tracking -0.03em): Sheet titles.
- **Title** (700, 1.25rem, tracking -0.02em): The sticky day, with the zone written after it.
- **Body** (400, 18px, line-height 1.4): Status, the empty sentence, and field text. The clock is this face at 700 / 1.75rem / tracking -0.03em, tabular. The fraction is this face at 400 / 1rem in quiet ink.
- **Label** (500, 0.85rem, tabular): The hour numeral under each cell. Field labels are the body face at 0.9rem in quiet ink, not this label.

### Named Rules

**The Two Voices Rule.** Archivo Narrow carries the board: the name, the sheet titles, the day, the hour numerals, and Aplicar. Atkinson Hyperlegible carries the status, the fields, the sentences, and every instant.

**The One Time Rule.** A register line is one clock on one baseline. A fractional second, when the timestamp has one, sits after it in quiet ink. The line has no second column.

## Layout

The band is full-bleed. Under it, one column, max-width 1120px, centered, with padding 28px 32px 64px. Sheets stack in that column with a 28px gap. Below 720px the band and the column insets drop to 12px, and the sheet's side padding drops to 10px.

The board is twenty-four equal columns, gap 6px (2px below 720px). Every cell is 220px tall and shares one baseline. The filter is a wrapping row, aligned to the end, gap 12px by 16px. A day header sticks to the top of the sheet while its rows pass underneath.

### Named Rules

**The Shared Baseline Rule.** The day is twenty-four equal columns on one ink line. An empty hour keeps its numeral and drops the step. An occupied hour rises in four steps, each 22% of the track, so the tallest step is 88%.

## Elevation & Depth

Depth is a paper stack plus one shadow. The page is bench paper; a sheet is lighter, edged by a hairline, and lifted once. Nothing else lifts. The recent hour is a zero-offset ring: a state mark, not a shadow to reuse for depth.

### Shadow Vocabulary

- **Sheet** (`box-shadow: 0 12px 28px rgba(28, 36, 56, 0.08)`): Under every card. The color is the band at 8% opacity.

### Named Rules

**The Sheet Rule.** The page is bench paper. A card is a lighter sheet with a hairline and one soft shadow. The recent hour is an indigo ring, not a lift and not a different fill.

## Shapes

Sheets round gently (12px). Fields and Aplicar match each other (8px). The recent-hour cell rounds just enough for its ring (4px). The lamp is a circle, 12px across with a 2px border. Focus is a 2px indigo outline, 3px outside the control.

### Named Rules

**The Step Cap Rule.** An hour step meets the baseline square. Only its top corners round, by 3px.

## Components

### Buttons

Aplicar is the only button. It is ink on paper, in the board face, and it does not use amber.

- **Shape:** Matching the fields (8px).
- **Primary:** Ink background, paper text, Archivo Narrow 700 at 1.05rem, tracking -0.02em, padding 10px 16px, no border.
- **Hover / Focus:** Hover swaps in pressed ink. Focus is the indigo outline. Disabled drops to opacity 0.45 and loses the pointer.
- **Secondary / Ghost / Tertiary:** None.

### Cards / Containers

A sheet is the only container. Two of them stack under the band. They do not nest.

- **Corner Style:** 12px.
- **Background:** Sheet, on bench paper.
- **Shadow Strategy:** The sheet shadow. See Elevation & Depth.
- **Border:** 1px hairline.
- **Internal Padding:** 22px on top, 20px on the sides, 18px on the bottom. The title sits 12px above the content. Below 720px the side padding is 10px.

### Inputs / Fields

The filter is two dates, labeled De and Até, then Aplicar.

- **Style:** Bench-paper fill, 1px hairline, 8px radius, padding 8px 10px. The value is Atkinson Hyperlegible at 1rem / line-height 1.2, in ink. The label above is the same face at 0.9rem in quiet ink, with a 4px gap.
- **Focus:** The indigo outline. The border does not change color.
- **Error / Disabled:** A bad range is a sentence in fault ink under the form, not a red stroke. An empty register is a sentence in ordinary ink. Date fields have no disabled style.

### Navigation

The band is the only navigation, and it does not link anywhere. It is at least 72px tall, padded 16px 32px, with the name and the connection at opposite ends and a 16px gap. The name is display type in paper. The connection is Atkinson Hyperlegible at 1.05rem, paper, with a 10px gap before the lamp.

The lamp is a 12px circle with a 2px paper border and an empty center. It fills with series amber, border included, only while the connection reads "ao vivo". Other states — "ligando", "reconectando", "sem ligação" — stay hollow. When a pulse arrives on an already open stream, the lamp ticks opacity down to 0.35 and back over 180ms, easing `cubic-bezier(0.16, 1, 0.3, 1)`. Reduced motion removes the tick.

### Hour board

The signature. Twenty-four equal buttons, one per hour, numeral under a track. The track ends in a 1px ink baseline. A step is full width, series amber, top corners 3px, height `calc(var(--degrau) * 22%)`. The index is 0 when the hour is empty, otherwise `ceil(count / max * 4)`, so the fullest hour in the current filter is always step 4 and 88% of the track.

An empty hour sets the step height to 0, disables the button, and keeps the numeral. The numeral is the label role, tabular. Below 720px that numeral is the board's own squeeze, 10px with tracking -0.04em, and that size is not a text style anywhere else.

The latest event's hour, when it has events, gets a 4px radius and `box-shadow: 0 0 0 2px var(--folha), 0 0 0 4px var(--faixa)`. The ring follows the latest hour, not the tallest step. Selecting an occupied hour toggles the hour-mark wash on that hour's register rows and does not restyle the cell. The step height eases over 180ms with the lamp's curve, and reduced motion removes the transition.

### Register

Days group the rows. The day is the title role, sticky, with the sheet color behind it so rows slide under: "18 de novembro de 2026, -03:00". It has 8px of vertical padding and 20px of space above.

Each row is a top hairline and 8px 4px of padding. The only content is the clock. Selected hours wash the row with hour mark. The raw timestamp sits on the row's title attribute, not in the line.

## Do's and Don'ts

### Do:

- **Do** paint every occupied hour in series amber (#e2a21a) on the shared ink baseline, and leave an empty hour as its numeral.
- **Do** mark the latest occupied hour with a 4px ring: 2px of sheet, then 2px of plantão indigo.
- **Do** read each instant in Atkinson Hyperlegible, tabular, with the fraction in quiet ink (#3e3a32).
- **Do** run both the board and the register on the same De / Até dates.
- **Do** theme the caret, the selection, the accent, and the scrollbar from the palette.

### Don't:

- **Don't** float the hours as a gray chart card or dress the page as a serial monitor.
- **Don't** set the board, the hours, or the name in monospace or a system display face. The faces are self-hosted Archivo Narrow and Atkinson Hyperlegible.
- **Don't** use series amber for buttons, headings, the band, or body text.
- **Don't** add a second fact to a register line. The line is the time.
- **Don't** use a hard offset shadow. The sheet shadow is `0 12px 28px rgba(28, 36, 56, 0.08)`.
- **Don't** add a dark theme. The scheme is light: paper page, indigo band.
