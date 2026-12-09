#pragma once

#include <cstdint>

namespace xmas {

// ============================================================================
//  EASY DEMO CONFIGURATION
//  Rediger scroller-teksten her (understoetter ogsaa danske tegn: AE/OE/AA -> Æ Ø Å)
// ============================================================================

inline constexpr const char* WINDOW_TITLE = "SILENT NIGHT - 3D Christmas Demo (Vulkan / DX12)";

inline constexpr uint32_t DEFAULT_WIDTH  = 1280;
inline constexpr uint32_t DEFAULT_HEIGHT = 720;

// Skift frit denne tekst til din egen julehilsen / credits / greetings!
// (Bruger C++ raw string R"XMAS(...)XMAS", saa linjeskift og "anfoerselstegn" virker direkte!)
inline constexpr const char* SCROLLER_TEXT = R"XMAS(   *** The Little Star in the Snow ***

It was Christmas Eve in a small village where fresh snow covered the rooftops, trees, and fields like a soft white blanket. Warm lights glowed from every window, and the smell of gingerbread, pine, and hot chocolate drifted through the air.

At the edge of the village lived a boy named Emil. He loved Christmas more than anything. Every year he looked forward to decorating the tree, opening presents, and spending time with his family.

But this Christmas felt different.

For several nights, Emil had noticed that the brightest star in the sky no longer shone as brilliantly as before. Each evening it seemed a little dimmer.

"I wonder if stars can be sad," he thought.

That night, he bundled up and walked through the snow. As he looked toward the sky, he suddenly saw a streak of light falling behind the old forest.

A star!

Emil ran as fast as he could through the snow-covered trees. Deep in the forest he found a small glowing star trapped in a snowdrift.

"Oh no," said Emil. "Are you the star that's missing from the sky?"

The star flickered weakly.

"I got lost," it whispered. "And now I can't find my way back."

Emil thought for a moment. He could have gone straight home to the warmth of his family, but Christmas was about helping others.

So he carefully picked up the tiny star and carried it with him.

On the way back to the village, he met Mrs. Jensen struggling with a heavy basket. Emil helped her home, and the star glowed a little brighter.

Further down the road, he found a small dog that had wandered away from its family. Emil reunited the dog with its owners, and the star shone even more brightly.

When he reached the village square, some children were trying to rebuild a snowman that had fallen apart. Emil helped them put it back together, and now the star sparkled almost as brightly as before.

"That's strange," said Emil.

"Not really," replied the star. "Every act of kindness fills me with light."

Emil smiled.

As the church bells began ringing on Christmas Eve, the star slowly rose into the air. Higher and higher it climbed until it found its place among the other stars in the night sky.

Suddenly, the heavens shone brighter than ever before.

Before disappearing into the distance, the star gave one final twinkle down to Emil.

"Thank you. You reminded me where the light of Christmas truly comes from."

Emil walked home through the snow. His family, the Christmas tree, and the warm hot chocolate were waiting for him. But he already felt as if he had received the greatest gift of all.

Because he had learned that the brightest light does not come from stars or Christmas decorations.

It comes from people who choose to help one another.

Merry Christmas!   ***

This is an AI-generated presentation, created entirely with AI.
Whether something like this belongs on Pouët is an open question, and one that will probably split opinions.
Sure, it could have been made prettier, smoother, and more visually impressive. But that's not the point.
The stiff-looking characters and awkward presentation are intentional and part of the experiment.
Personally, I don't care whether a release is AI-generated or hand-crafted, as long as it's clearly labelled as such.
Whatever your opinion on AI, I wish everyone in the demoscene a Merry Christmas and a Happy New Year.   ***                                                                                                                                                  )XMAS";

// Scroller speed (pixels per second at 720p reference height)
inline constexpr float SCROLLER_SPEED = 145.0f;

// Audio settings
inline constexpr uint32_t AUDIO_SAMPLE_RATE = 44100;

} // namespace xmas
