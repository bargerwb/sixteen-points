// In-memory cues also work when the folder is opened directly from disk.
const film = document.querySelector('video[aria-labelledby="name"]');
const cc = film.addTextTrack('captions', 'English', 'en');
cc.mode = 'hidden';
for (const [start, end, text] of [
  [0, 2.7, 'Rain patters. A crayon scratches across paper.'],
  [3.4, 6.2, 'Quick, uneven strokes'],
  [6.85, 8.73, 'The paper rustles.'],
  [8.9, 10.18, 'A high squeak. A tiny rustle.'],
  [10.3, 12.38, 'A low note swells beneath the scratching.'],
  [12.55, 13.94, 'Two soft taps on paper'],
  [14.04, 15.37, 'A high note rings out.'],
  [15.5, 16.45, 'A soft scuff'],
  [16.61, 17.87, 'Small hooves tap the wood.'],
  [19.12, 20.6, 'Two sniffs. A twig ticks.'],
  [21.42, 22.93, 'A child draws a quiet breath.'],
  [23.01, 24.99, 'A faint flutter. Rain.']
]) cc.addCue(new VTTCue(start, end, text));
