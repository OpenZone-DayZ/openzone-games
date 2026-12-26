# Where the sounds come from

`tools/make_sounds.py` makes every sound in `OpenZone_Games/sounds`. All but those of
a deck shuffled in the hands (the last section) it makes from numbers:
white noise shaped into the bands a card makes, a few damped low tones for cards
landing on cloth, envelopes and timings written in the script, and fixed seeds,
so that every run gives the same files. Nothing was recorded for them and they
contain no audio of anybody else's: no sample, no sound library, no download.
They are the mod's own, under its licence.

The script writes 16-bit mono WAV files at 44.1 kHz into `build/sounds` (outside
git) and encodes each with ffmpeg's `libvorbis`, quality 4, with ffmpeg's
bit-exact flags, into the `.ogg` the mod carries. The design gives a sound
15 m (design §17); the loudness of each is the `volume` of its shader in the
script's table.

The six sounds of the sleights (card sharp's design §6.1: `slip`, `swap`, `toss`,
`deckin`, `deckout`, `pick`, added 2026-11-25) are made the same way and are
quieter (`volume` 0.30): each is played on the client of the one who does the
sleight and on the clients of those who saw it, never through the place.

The seven sounds of the boards and the dice (boards and dice design §15: `piece`,
`capture`, `crown`, `check`, `roll`, `over`, `click`, added 2026-11-26) are the
design canvas's mockups' own, made the same way: the mockups build them in the
browser out of band-passed noise bursts and short oscillator tones, and the script
builds them out of the same numbers -- the same filter (the browser's band-pass
biquad), the same envelopes, the same frequencies and timings. All but `click` are
heard on the place, as the cards are; `click`, the card sharp's kit at work, only on
the client of the one who works it.

The three sounds of the dice tables (`rattle`, `land`, `dieslip`, added 2026-11-27) are
the redone canvas's own (its boards of that day), made the same way out of its numbers:
the dice rattling in a can shaken (thirteen clacks), the dice landing on the felt, a die
clacking into a can. None of them is heard through the place. The window of a client plays
`rattle` and `land` with the throw it shows -- the can shaken, the dice flying out -- in
place of the place's `roll`, which that client then leaves unplayed; `dieslip` sounds on
the clients that see a die slipped in (the one who does it and those who noticed), as the
die gets to the can.

## A deck shuffled in the hands: a recording

The four sounds of a deck shuffled in the hands (`chopa`, `chopb`, `chopc`, `square`, added
2026-12-26) are cut out of a recording: "Shuffling cards 01.WAV" by VKProduktion, published on
2014-02-05 at <https://freesound.org/people/VKProduktion/sounds/217502/> under CC0 1.0 (the
author gave up his rights to it: it may be changed and shipped, and nobody has to be named).
`217502__vkproduktion__shuffling-cards-01.mp3` is the preview the page plays to everybody,
taken on 2026-12-26.

The script cuts it by the times written in it. `chopa`, `chopb` and `chopc` are six of its
shuffling strokes, two takes to a sound, of which the game picks one each time: a pack drawn out
of the deck and dropped onto the others, with the drop 0.32 s after the beginning in every take.
`square` is its two knocks of the deck, 0.2 s apart. The low rumble is filtered out, the takes
are brought to one loudness and the sharpest clicks are softened; `volume` is 0.50. The clip of
the shuffle calls them itself, by the number of its event (the deck's `AnimEvents` in
`config.cpp`), 0.32 s ahead of the hand, so they sound on the client of everybody near enough,
in time with the hands, and nothing of them goes over the network.
