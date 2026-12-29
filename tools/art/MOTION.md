# Tama Habit motion and art standard

Every pet, every movement and every picture of a pet in this app follows this page. It was agreed on
29 December 2026 with version 7.0. `node tools/art/check.mjs` tests the rules marked **[tested]**, and
`tools/test.sh` runs it. The generator refuses pictures that break those marked **[generator]**.

![Walk, jump, wave, eat and read of one pet](moves.png)

## 1. The look

1. Draw on dots: whole pixels, no blur and no half-transparent edges. One dot is 2 x 2 pixels on the device.
2. Every pet has a one-dot dark outline, a body colour, a shadow and a light from the top left.
3. The head is large, about half of the height. The body is small and round.
4. You must know the pet by its outline alone, in every picture. When a hand gets lost in front of the
   tail, use the other hand.
5. All eight pets share the same body, eyes and mouths. Ears, tail, markings and colours make the difference.
6. A species uses at most 63 colours. **[generator]**
7. The eight original pets stay as they are. A new pet or a new face needs the owner's yes.

## 2. Arms, hands, legs and feet

1. An arm is one short curve. It has no elbow and no wrist.
2. It starts narrow inside the body, without a line at the shoulder, and ends in a round hand that is
   wider than the arm.
3. A raised hand shows its palm in a softer colour. The axolotl has smooth hands without one.
4. An arm goes up to 130 degrees at most, so it never covers the face. **[tested]**
5. A leg is a short thigh out of the body and a foot with a heel and a toe. It has no knee.
6. Feet must stand out from the floor and from each other. The far leg and the far arm are darker.
7. Things are held in the hands, never in front of them, and they go over the clothes. A thing may rest on
   the floor but not sink into it.

## 3. The movement

1. Move the parts one by one: feet, body, head, ears, tail and arms are layers of their own.
2. The body goes first, the head one picture later, ears and tail last.
3. Pictures have their own holding time. Main pictures stay 4 to 14 ticks, those between stay 1 to 3. One tick
   is 50 ms.
4. A jump is a crouch, a stretch, a high point that stays a little longer, and a squash on landing. **[tested]**
   Only a fright starts without a crouch.
5. In a walk the foot on the floor keeps its place. The pet moves only when the picture changes, by the dots
   written in that picture. **[tested]**
6. Big and super pets walk in eight pictures of two ticks. Each arm swings against the leg on its side. Babies are
   too round for steps, so they hop.
7. A pet turns before it walks and again before it looks at you.
8. The head never moves more than 6 dots up or down, or 3 dots sideways, between two pictures. **[tested]**
9. A movement that repeats must run into its own beginning without a jolt.
10. Even a pet that stands still breathes, and it blinks.
11. An egg has no arms or legs: it rocks and shows its eyes, nothing else.

## 4. How to add a movement

1. Write its key pictures in `moves.mjs`. `REST` in `body.mjs` lists everything a picture can set. Set only what
   changes, and use pictures that exist where you can.
2. Look at it for all eight pets in all three sizes: `node tools/art/preview.mjs <movement> out.png 3`. Then look
   at it moving, at normal speed and slowly.
3. Something new to hold goes into `things.mjs`, drawn to fit between two paws.
4. Run `node tools/art/check.mjs`, then `node tools/art/gen_assets.mjs`.
5. Play it in `main/bd_pet.c` with `play(p, BD_CLIP_<NAME>)`. Code moves the pet through the room and adds bubbles,
   notes and hearts. It never slides a pet that stands on its feet.
6. Run `tools/test.sh` and the screen tests. `tests/test_bd_pet.c` fails when a picture is never shown.
7. Look at it once with a hat, glasses and a scarf. They follow the head by themselves.

## 5. Ready for release?

- [ ] All eight pets in three sizes looked at, moving
- [ ] No sliding foot, no lost hand, no covered face
- [ ] Clothes sit right in every picture
- [ ] All tests pass
- [ ] Before and after pictures are in the Idea Book
- [ ] A child has seen it and likes it

## 6. Where the rules come from

- The first Tamagotchi builds a pet from a top and a bottom half that change on their own:
  [program notes](https://github.com/carmin777/tamagotchi-p1-c/blob/main/re/notes/0x400-0x5FF.md)
- Known by the outline, covered joints: Kenji Watanabe, Digimon,
  [art book interview](https://garmtranslations.wordpress.com/2018/12/22/digimon-ver-15-artbook-kenji-watanabe-special-interview/)
- Large hands and feet on 16 x 16 dots:
  [Famitsu interview, in Japanese](https://www.famitsu.com/news/201307/05035910.html)
- Crouch, stretch, squash and parts that follow late:
  [animation principles on a pixel character](https://cxong.github.io/2023/03/12-principles-of-animation),
  [breathing lesson](https://web.cs.wpi.edu/~claypool/courses/frontiers-06/samples/pixel-artist/chapter10.htm),
  [walk cycle](https://www.powerhoof.com/?p=975)

Only the ideas come from there. Every picture in this app is our own drawing.
