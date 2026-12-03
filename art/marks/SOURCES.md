# Where the marks come from

`tools/make_marks.py` draws every picture in this folder and in
`OpenZone_Games/gui/imagesets/ozg_marks_ca.paa`: a noticer's pencil smudges from
numbers (`_smudges.png` shows the ninety-nine on the corner of each back,
`art/cards/<style>/back.png`, which `tools/make_cards.py` draws), and what a
reader is shown: the label with a card's face, its rank in the cards' own font
(Oswald, `art/fonts/oswald`, SIL Open Font License) and its suit the cards' own,
both as `tools/make_cards.py` draws them, and the pin, from numbers. `_labels.png`
shows some labels, each in its four turns. (Until 2026-12-02 a reader's face was
pencilled on the back with two fonts of Windows; until 2026-12-03 a noticer saw a fault
drawn into the back's pattern.)

The speck a noticed face shows is drawn from numbers too. Its ninety-nine places
on the faces of a style are found by reading every face
`art/cards/<style>/c_*.png` against the paper round it: a place lies on a line
6 px in from the card's edge, where no face of the style carries ink.
`<style>_specks.png` shows them on one face and on the ink of all the faces.
