# YIPP — After Dark / NAL Engine

A nighttime office adventure for the original Game Boy. Digital entities use mutable 8/8/5 integer neural networks, inherited weights and energy-driven reproduction. Player interactions change trust and reinforce a neural bias. The original NAL petri-dish prototype is preserved in src/lab.c.

## Play

D-pad: walk. A: talk to adjacent colleague, feed nearby entity or plant an energy signal (uses charge). B: talk or scan nearby entity. A/B/START close dialogue. SELECT: dismiss scan. START: pause. Charge regenerates slowly. Entities move, consume signals, reproduce and expire independently.

## Office editor

The static browser editor lives in docs/index.html. Enable GitHub Pages under Settings > Pages > Deploy from a branch > main > /docs. The expected address is https://joramvanloenen.github.io/NAL/ . Alternatively download docs/index.html and open it locally. Paint tiles or stamp rooms, export JSON for editable backups, and export office.h to replace src/office.h through GitHub. A push triggers a fresh ROM build. Layout is currently 64 by 48 tiles with a camera-following 20 by 15 viewport. The editor supports zoom and migration of original maps. Select tiles to inspect their type, set doors initially closed, and edit people names, dialogue and 32×32 four-shade portraits. Portraits can be painted or imported from images. JSON exports include character metadata. ROM export supports up to 32 static colleagues. The starter map is fictional. Do not commit private office information without permission.

## ROM

Open GitHub Actions and download the YIPP-AfterDark-ROM artifact from a successful build. Extract YIPP_AfterDark.gb to the handheld GB folder and regenerate its game index. Local build: make GBDK=/path/to/gbdk. The original prototype is still available via make NAL.gb GBDK=/path/to/gbdk.

## Current limitations

Scrolling office, simple placeholder art and neural entity behavior; no persistent saves, generated dialogue, autonomous staff movement, or sensors yet. Colleague dialogue is authored in the editor, not AI-generated. Runtime hardware testing is still needed.
