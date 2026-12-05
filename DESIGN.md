---
name: SmartGen HSC941 Monitor
description: Dark annunciator-style status and control UI for a standby generator, on a web dashboard and a wall-mounted touch panel.
colors:
  bg: "#0c0e14"
  surface: "#141720"
  card: "#1a1e2b"
  border: "#252a3a"
  text: "#dee2ec"
  dim: "#8b93b3"
  faint: "#3a4060"
  ok-green: "#22c55e"
  warn-amber: "#f59e0b"
  fault-red: "#ef4444"
  accent-blue: "#3b82f6"
  accent-cyan: "#06b6d4"
  gauge-track: "#1e2235"
  gauge-card: "#1f2436"
  gauge-border: "#2d3350"
  phase-a: "#f87171"
  phase-b: "#fbbf24"
  phase-c: "#60a5fa"
  panel-bg: "#1e2024"
  panel-surface: "#282b30"
  panel-label: "#8d8d8d"
typography:
  display:
    fontFamily: "Inter, system-ui, -apple-system, sans-serif"
    fontSize: "1.8rem"
    fontWeight: 700
  title:
    fontFamily: "Inter, system-ui, -apple-system, sans-serif"
    fontSize: "1rem"
    fontWeight: 700
    letterSpacing: "-0.02em"
  body:
    fontFamily: "Inter, system-ui, -apple-system, sans-serif"
    fontSize: "0.85rem"
    fontWeight: 600
  label:
    fontFamily: "Inter, system-ui, -apple-system, sans-serif"
    fontSize: "0.72rem"
    fontWeight: 600
    letterSpacing: "0.06em"
  panel-display:
    fontFamily: "Montserrat"
    fontSize: "40px"
  panel-body:
    fontFamily: "Montserrat"
    fontSize: "18px"
  panel-label:
    fontFamily: "Montserrat"
    fontSize: "14px"
rounded:
  sm: "6px"
  md: "8px"
  lg: "10px"
  xl: "12px"
  pill: "20px"
spacing:
  xs: "8px"
  sm: "12px"
  md: "14px"
  lg: "20px"
components:
  card:
    backgroundColor: "{colors.card}"
    textColor: "{colors.text}"
    rounded: "{rounded.lg}"
    padding: "14px"
  badge:
    textColor: "{colors.ok-green}"
    rounded: "{rounded.pill}"
    padding: "3px 8px"
    typography: "{typography.label}"
  control-button:
    textColor: "#ffffff"
    rounded: "{rounded.md}"
    padding: "14px 10px"
  modal:
    backgroundColor: "{colors.card}"
    textColor: "{colors.text}"
    rounded: "{rounded.xl}"
    padding: "24px"
  toast:
    backgroundColor: "{colors.card}"
    textColor: "{colors.text}"
    rounded: "{rounded.md}"
    padding: "10px 20px"
---

# Design System: SmartGen HSC941 Monitor

## Overview

**Creative North Star: "The Annunciator Panel"**

The interface behaves like the lamp panel on industrial switchgear. Its face is dark and quiet while the generator is healthy, and colour appears only where a state needs to be read: green for running and connected, amber for a warning, red for a shutdown or a lost link. Everything else is neutral text on a dark surface.

Two surfaces share the system. The web dashboard is the reference: when the two disagree, the dashboard's values are the ones recorded here as normative. The touch panel currently uses its own neutral greys, recorded below as drift, not as a second palette.

**Key Characteristics:**
- Dark, low-glare surfaces in a blue-tinted navy.
- Status colour is information, never decoration.
- Dense cards of labelled readings with right-aligned, tabular numerals.
- Round gauges for the four headline readings on the dashboard; large numerals with bars on the panel.
- Small uppercase labels with wide tracking; large bold numerals.

## Colors

A dark navy neutral ramp carrying three status colours and one interactive accent.

### Primary
- **Signal Blue** (`accent-blue`): the active navigation tab, the confirm button in dialogs, hover outlines. Paired with **Cyan** (`accent-cyan`) only in the header logo tile and the mobile action button.

### Secondary
- **Running Green** (`ok-green`): connected, running, auto mode, "all clear".
- **Warning Amber** (`warn-amber`): warnings and manual mode.
- **Fault Red** (`fault-red`): shutdowns, offline, stop mode, destructive confirmation.

### Tertiary
- **Phase A / B / C** (`phase-a`, `phase-b`, `phase-c`): red, yellow and blue tints used only to tell the three phases apart in the electrical view.

### Neutral
- **Night** (`bg`): page background.
- **Deck** (`surface`): header, navigation, sidebar, inset tiles.
- **Plate** (`card`): cards, dialogs, toasts.
- **Seam** (`border`): 1px card and divider lines.
- **Reading** (`text`): values and body text.
- **Legend** (`dim`): labels, units, secondary text.
- **Unlit** (`faint`): unlit lamps, tracks and scrollbars only. It is too dark for text; captions and inactive entries use `dim`.
- **Gauge set** (`gauge-track`, `gauge-card`, `gauge-border`): a slightly lighter card and its ring track for the gauge row.

### Touch panel
The panel uses the dashboard's neutrals: Deck for the tab area, Plate for cards and buttons, Seam for hairlines, Reading and Legend for text. Its Overview page has no round gauges: four large readings (voltage, frequency, load, fuel) sit in one card, with a bar under load and fuel. Readings are plain rows divided by a Seam hairline, never a box per row. The three `panel-*` greys are the old palette, kept in the record only so old screenshots can be read; the header badges and the Power page's phase colours have not been moved yet.

### Named Rules
**The Lamp Rule.** Green, amber and red mean a state. They are never used for decoration, grouping or emphasis.

**The Tint Rule.** A status fill is the status colour at about 9% opacity with a border at about 19%, with the full colour reserved for the text or lamp.

## Typography

**Web font:** Inter, falling back to the system UI font. No font file is shipped, so most devices render the fallback.
**Panel font:** Montserrat, bitmap sizes 14, 16, 18, 28 and 40 px. 28 px is the header status sentence only.

**Character:** A single sans-serif in two weights of voice: small, uppercase, widely tracked labels, and large bold numerals.

### Hierarchy
- **Display** (700, 1.8rem web / 40px panel): gauge centre values and headline readings.
- **Title** (700, 1rem, -0.02em): page title and dialog headings.
- **Body** (600, 0.85rem web / 18px panel): reading values in tables; numerals are tabular.
- **Label** (600, 0.62–0.75rem web / 14px panel, 0.03–0.06em, uppercase): card headings, tabs, badges, units, table labels.

### Named Rules
**The Tabular Rule.** Any value that updates live uses tabular numerals and right alignment, so digits do not shift as readings change.

## Layout

**Web.** A sticky header and tab bar over a centred column (max 1400px, 16–20px padding). A 76px fixed sidebar holds the controls from 769px up; below that they move to a floating action button. Content is rows of cards on a 12px gap: four gauges across, then two- and three-column rows. Gauges drop to two across at 1024px; two-column rows stack at 600px. The root size steps from 16px to 15px at 768px, and the header and badges shrink again at 600px and 380px.

**Panel.** A fixed 1024x600 screen. The header strip leads with a status lamp and a one-line status sentence at 28px (the same wording as the dashboard's status band, shortened to fit), then the clock and the link and mode badges. Tabbed content sits beneath, and a row of control buttons along the bottom.

## Elevation & Depth

Flat. Depth comes from the three neutral steps (Night, Deck, Plate) and 1px Seam borders. Shadows appear in two places only: the glow around a lit annunciator lamp, and the floating action button with its menu items. The header and dialog backdrop use a background blur.

### Shadow Vocabulary
- **Lamp glow** (`0 0 6px` in the lamp's own colour; 4px for blue): marks an annunciator lamp as lit.
- **Floating control** (`0 4px 20px rgba(0,0,0,.4)`; `0 2px 10px rgba(0,0,0,.35)` for menu items): lifts the mobile action button above the page.

## Shapes

Softly rounded rectangles: 10px on cards, 12px on dialogs, 8px on buttons, tiles and toasts, 6px on small inset areas, and fully rounded pills (20px) for badges. Lamps and the floating button are circles. Borders are 1px; the phase tiles carry a 2px coloured top edge.

## Components

### Buttons
- **Control buttons:** 8px radius, 14px by 10px padding, uppercase bold 0.78rem white text, each on a two-tone diagonal gradient in its own colour: green Start, red Stop, blue Auto, amber Manual (dark text), teal Gen On, crimson Gen Off, purple Fault Reset. Recorded as it exists; not adopted as a rule.
- **States:** a faint white overlay on hover, a slight press-in on active, 35% opacity when disabled.
- **Dialog buttons:** 6px radius; cancel is Deck with a Seam border, confirm is Signal Blue, destructive confirm is Fault Red.
- **Panel buttons:** 10px radius, outlined. Only Start (green) and Stop (red) are coloured; the rest are neutral. A static outline marks the current mode or switch position: green for Auto and on-load, amber for Manual and Stop. Unavailable buttons are dimmed, and a tap says why.

### Badges
- **Style:** pill, 0.62rem uppercase bold, tinted fill with a matching border (see the Tint Rule).
- **State:** green for online and auto, amber for manual, red for offline and stop. The offline badge pulses and carries the reason.

### Cards
- **Corner Style:** 10px.
- **Background:** Plate with a 1px Seam border; the gauge row uses the lighter gauge set.
- **Header:** a 10px by 14px strip with a dimmed 16px icon and an uppercase Legend-coloured title, separated by a Seam line.
- **Internal Padding:** 14px.

### Navigation
- Uppercase 0.75rem tabs in Legend colour; the active tab is Signal Blue with a 2px underline. Sticky under the header.

### Gauges
- A 140px ring with a 10px rounded track; the fill colour follows the reading's state and animates over 0.8s. The value sits in the centre with its unit beneath, a label under the ring and the range below that.

### Status band
- One band at the top of Monitoring: an 18px lamp, a 1.5rem bold sentence, and one line of detail. It answers "is it running and healthy?" in words, for example "Running and carrying the load" or "Shut down: Low Oil Press".
- Tinted green when running, amber for a warning or when the generator will not start by itself, red for a shutdown (see the Tint Rule). Standing by in Auto and no-contact stay on plain Plate, with a green or unlit lamp.
- On phones the band also carries the offline reason and the mode, which the header drops.

### Annunciator
- Active alarms are listed first as tinted rows in red (shutdown) or amber (warning), gently pulsing. When none are active a single green "all clear" row takes their place. The full lamp grid is collapsed by default: unlit entries are Unlit-coloured with a dark lamp; lit ones glow.

### Dialogs and Toasts
- **Confirm dialog:** centred Plate card, 12px radius, 24px padding, over a 65% black blurred backdrop. Every command that moves machinery goes through it.
- **Toast:** slides up from the bottom centre; border tinted green for success, red for failure. The panel's toast is a filled 8px-radius label in the same position, grey for sent, green for accepted and red for failed.

## Do's and Don'ts

### Do:
- **Do** treat the web dashboard's values as the reference when the two surfaces disagree.
- **Do** keep status colour for status: green, amber and red each mean one thing everywhere.
- **Do** show an unknown reading as `--` and say why the link is down.
- **Do** use tabular, right-aligned numerals for anything that updates live.
- **Do** stay within the panel's registered Montserrat sizes (14, 16, 18, 28, 40 px), or register a new size in the component first.
- **Do** show unknown as unknown: with no contact, readings are `--`, the alarm badge reads UNKNOWN and controls are disabled.
- **Do** keep a visible 2px Signal Blue focus ring on every control.

### Don't:
- **Don't** add new grey neutrals to the touch panel; move it toward the dashboard's navy ramp.
- **Don't** add shadows to cards or other resting surfaces.
- **Don't** treat the control buttons' gradients and seven colours as a pattern to extend; they are recorded, not endorsed.
- **Don't** hand-edit the panel's EEZ-generated files to change layout.
