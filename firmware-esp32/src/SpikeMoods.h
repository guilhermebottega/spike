#pragma once

// Humores do rosto (firmware 1.4.1, item 4b): os 7 originais mais
// 8 do catálogo do painel (data/faces.js) que usam só os traços
// que o firmware já desenha (olhos, boca, sobrancelha).
enum FaceMood {
  MOOD_DEFAULT = 0,
  MOOD_HAPPY = 1,
  MOOD_CURIOUS = 2,
  MOOD_ANGRY = 3,
  MOOD_SLEEPY = 4,
  MOOD_ASLEEP = 5,
  MOOD_SCARED = 6,
  MOOD_FOCUSED = 7,            // "focused" — concentrado
  MOOD_PARTY = 8,              // "party" — festa
  MOOD_GAMER = 9,              // "gamer" — modo gamer
  MOOD_SILENT = 10,            // "silent" — silencioso
  MOOD_YAWN = 11,              // "yawn" — bocejo
  MOOD_STAR_EYES = 12,         // "star_eyes" — olhos de estrela
  MOOD_HEART_EYES = 13,        // "heart_eyes" — olhos de coração
  MOOD_EXAGGERATED_SCARE = 14  // "exaggerated_scare" — susto exagerado
};
