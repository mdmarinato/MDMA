/* SPDX-License-Identifier: GPL-3.0-only */
const fs = require('node:fs');
const vm = require('node:vm');

const html = fs.readFileSync(process.argv[2], 'utf8');
const engine = html.match(/<script[^>]+id="eng"[^>]*>([\s\S]*?)<\/script>/)[1];
const marker = '  return E;';
if (!engine.includes(marker)) throw new Error('stable-v0.5 generator not found');
const moduleBox = {exports: {}};
const source = engine.replace(marker, `
  E.patternFactory = { names: GENERATED_NAMES, alienBass: ALIEN_BASS, pluckIntro: buziosPluck,
    profile(kit){applyKit(kit);return this.capture()},
    capture(){return {D:{...D},P:{...P},edits:JSON.parse(JSON.stringify(editTargets))}},
    holdBass: HD, holdLength: defaults.hlm,
    factory(scene, variation, kit, layer) {
      // The INTRO percussion also reads P.seed through buildOld().
      P.seed = defaults.seed;
      return buildFull(scene, variation, kit, layer, P.seed);
    },
    generated(name, seed) {
      generatedCities = [{ name, seed }];
      loadCity(3);
      return {
        bpm: P.bpm, tonic: P.key, swing: P.swing,
        profile:this.capture(),lead: MC.lead.slice(), edits: editTargets.lead.slice()
      };
    },
    pattern(scene, variation, layer) {
      P.bank = scene;
      const name = generatorOrder[layer];
      P.vari[name] = variation;
      return patternFor(name);
    }
  };
  return E;`);
vm.runInThisContext('(function(module){' + source + '\n})')(moduleBox);
const moduleBoxInstance=moduleBox.exports(44100).patternFactory;
const {factory, names, generated, pattern, alienBass, pluckIntro, holdBass, holdLength} = moduleBoxInstance;
const recipes = names.map((name, i) => {
  const recipeSeed = 34907 + 70249 * i;
  return {name, seed: recipeSeed, ...generated.call(moduleBoxInstance,name, recipeSeed)};
});
const rows = ['kick', 'hat', 'open', 'clap', 'perc', 'noise'];
const mask = values => values.reduce((bits, value, step) => bits | (value ? 1 << step : 0), 0);
const literal = values => '{' + values.join(', ') + '}';
const table = (name, type, row) => {
  const cities = Array.from({length: 3 + recipes.length}, (_, city) => {
    const recipe = recipes[city - 3];
    if (recipe) generated.call(moduleBoxInstance,recipe.name, recipe.seed);
    const scenes = Array.from({length: 4}, (_, scene) => {
      const variations = Array.from({length: 8}, (_, variation) =>
        '            ' + row(layer => recipe ? pattern(scene, variation, layer)
          : factory(scene, variation, [0, 2, 1][city], layer)));
      return '        {\n' + variations.join(',\n') + '\n        }';
    });
    return '    {\n' + scenes.join(',\n') + '\n    }';
  });
  return 'static const ' + type + ' ' + name + '[' + cities.length + '][4][8] = {\n' + cities.join(',\n') + '\n};\n';
};
const header = '/* Generated from stable-v0.5.html by tools/mdma_patterns.cjs. */\n';
const drums = table('groove_patterns', 'GroovePattern', get => {
  const drum = get(0), bass = get(1);
  const notes = bass.bass_notes.map((note, i) => note < 0 ? note : note + bass.bass_octave[i] * 12);
  return literal([literal(rows.map(row => mask(drum[row]))), literal(notes),
    mask(bass.bass_accent), mask(bass.bass_slide)]);
});
const melody = table('melody_patterns', 'MelodyPattern', get => {
  const pluck = get(2), lead = get(3), amb = get(4), sparks = get(5);
  return literal([pluck.pluck_notes, pluck.pluck_density, pluck.pluck_spacing, lead.lead_notes, lead.lead_timbre,
    lead.lead_phrase, amb.amb_mode, amb.amb_br, amb.amb_density, amb.amb_reverb, sparks.spk_pitch, sparks.spk_density, sparks.spk_pan].map(literal));
});
fs.writeFileSync('firmware/src/mdma_groove_patterns.h', header + drums);
fs.writeFileSync('firmware/src/mdma_melody_patterns.h', header + melody);
// Lab-only independent drum/bass row lookup. Preserve every existing
// hit mask, signed note and articulation; no RAM expansion or new notes.
const drumRows=new Map(),bassRows=new Map();
function internRow(map,values) {
  const key=literal(values);
  if(!map.has(key))map.set(key,{id:map.size,values});
  return map.get(key).id;
}
const packedGroove=table('groove_packed_patterns','uint16_t',get=>{
  const drum=get(0),bass=get(1);
  const drumRow=rows.map(row=>mask(drum[row]));
  const bassRow=[literal(bass.bass_notes.map((note,i)=>note<0?note:note+bass.bass_octave[i]*12)),
    mask(bass.bass_accent),mask(bass.bass_slide)];
  const d=internRow(drumRows,drumRow),b=internRow(bassRows,bassRow);
  if(d>=512||b>=128)throw new Error('groove row index exceeds 9+7-bit capacity');
  return String(d|(b<<9));
});
fs.writeFileSync('firmware/src/mdma_groove_packed.h',header+
  'typedef struct { int8_t note[16]; uint16_t accent, slide; } GrooveBassRow;\n'+
  'static const uint16_t groove_packed_drums['+drumRows.size+'][6]={\n'+
  [...drumRows.values()].map(r=>literal(r.values)).join(',\n')+'\n};\n'+
  'static const GrooveBassRow groove_packed_basses['+bassRows.size+']={\n'+
  [...bassRows.values()].map(r=>literal(r.values)).join(',\n')+'\n};\n'+packedGroove+
  'static inline const uint16_t *groove_packed_hits(uint16_t id){return groove_packed_drums[id&511u];}\n'+
  'static inline const GrooveBassRow *groove_packed_bass(uint16_t id){return &groove_packed_basses[id>>9];}\n');


// Only these seven lanes are read by the instrument. Store each distinct
// row once. Reusing the same table traversal preserves city and scene order.
const lanes = new Map();
const compact = table('melody_patterns', 'MelodyPattern', get => {
  const p=get(2), l=get(3), s=get(5);
  return literal([p.pluck_notes, p.pluck_density, p.pluck_spacing, l.lead_notes,
    s.spk_pitch, s.spk_density, s.spk_pan].map((row, i) => {
    const type = i === 0 || i === 3 ? 'int8_t' : 'uint8_t';
    const key = type + ':' + literal(row);
    if (!lanes.has(key)) {
      const name = 'melody_row_' + lanes.size;
      lanes.set(key, {name, index: lanes.size, row, code: 'static const ' + type + ' ' + name + '[16]=' + literal(row) + ';'});
    }
    return lanes.get(key).name;
  }));
});
fs.writeFileSync('firmware/src/mdma_melody_rows.h',
  header + [...lanes.values()].map(r => r.code).join('\n') + '\n' + compact);
// Lab-only flash reduction. Same exact source rows and traversal; a 10-bit
// index replaces each 32-bit pointer, packed as nine bytes per pattern.
if (lanes.size > 1024) throw new Error('too many melody rows for 10-bit index');
const packed = table('melody_packed_patterns', 'MelodyPacked', get => {
  const p=get(2), l=get(3), s=get(5);
  const ids = [p.pluck_notes,p.pluck_density,p.pluck_spacing,l.lead_notes,
    s.spk_pitch,s.spk_density,s.spk_pan].map((row,i) => {
      const type = i === 0 || i === 3 ? 'int8_t' : 'uint8_t';
      const entry = lanes.get(type + ':' + literal(row));
      if (!entry) throw new Error('packed row differs from reference traversal');
      return entry.index;
    });
  const bytes = Array(9).fill(0);
  ids.forEach((id,i) => {
    const bit=i*10, at=bit>>3, shift=bit&7;
    bytes[at] |= (id << shift)&255;
    bytes[at+1] |= (id << shift)>>8;
  });
  return literal(bytes);
});
fs.writeFileSync('firmware/src/mdma_melody_packed.h',header +
  'typedef uint8_t MelodyPacked[9];\n' +
  'static const uint8_t melody_packed_rows['+lanes.size+'][16] = {\n' +
  [...lanes.values()].map(r=>literal(r.row.map(v=>v&255))).join(',\n')+'\n};\n'+packed+
  'static inline const uint8_t *melody_packed_row(const uint8_t *pattern,unsigned lane) {\n'+
  '    unsigned bit=lane*10u, at=bit>>3;\n'+
  '    unsigned id=((pattern[at] | ((unsigned)pattern[at+1]<<8))>>(bit&7u))&1023u;\n'+
  '    return melody_packed_rows[id];\n}\n');


const colours = ['BBE46E','38BFFF','EAC568','FF704F','A69CFF','74D192','E8DF9F','FF80A7',
  'E986EA','DEA368','FFB35C','DBF54B','80A4E7','4ADDCC','CBA3DB','B6CCD9'];
const transliterate = name => name === 'ЧОРНОБИЛЬ' ? 'CHORNOBIL'
  : name.replace('Á', '~').replace('Ô', '^').replace('Ã', '`');
const recipeC = recipes.map(({name, seed, bpm, tonic, swing, lead, edits}, i) => {
  const rgb = colours[i].match(/../g).map(n => parseInt(n, 16));
  const colour = ((rgb[0] >> 3) << 11) | ((rgb[1] >> 2) << 5) | (rgb[2] >> 3);
  return '    ' + literal([JSON.stringify(transliterate(name)), seed, bpm, tonic, swing, colour,
    Math.round(32768 * lead[0]), Math.round(2**24 * .3 * 10**lead[2]),
    literal(edits.map(v => Math.round(v * 20)))]) + ',';
});
const bassNotes = Array.from({length: 32}, (_, step) => alienBass[step]?.[0] ?? -1);
const slides = bassNotes.reduce((bits, _, step) => bits + (alienBass[step]?.[1] ? 2**step : 0), 0);
const pluckNotes = Array.from({length: 32}, (_, step) => pluckIntro[step] ?? -1);
fs.writeFileSync('firmware/src/mdma_city_recipes.h', header +
  'static const CityRecipe city_recipes[] = {\n' + recipeC.join('\n') + '\n};\n' +
  'static const int8_t city_alien_bass[32] = ' + literal(bassNotes) + ';\n' +
  '#define CITY_ALIEN_SLIDES 0x' + slides.toString(16) + 'u\n' +
  'static const uint8_t city_hold_bass[] = ' + literal(holdBass) + ';\n' +
  '#define CITY_HOLD_LENGTH ' + holdLength + 'u\n' +
  'static const int8_t city_buzios_pluck[32] = ' + literal(pluckNotes) + ';\n');

const profiles=[...[0,2,1].map(kit=>moduleBoxInstance.profile(kit)),...recipes.map(r=>r.profile)];
const controls=['plBr','plQ','plDen','spkBr','spkQ','spkDen','ambBr','ambQ','ambDep','bAcid','ldSend','plSend','ambRv','spkSend','sendR','sendD','drv'];
const params=['cut','res','env','dec','master','rvLp','rvLvl','dlLvl','dlFb','acidLvl'];
fs.writeFileSync('firmware/src/mdma_timbres.h',header+
 'typedef struct { int32_t '+[...controls,...params].join(',')+'; uint32_t edits[6]; } CityTimbre;\n'+
 'static const CityTimbre city_timbres[] = {\n'+profiles.map(({D,P,edits})=>literal([
 ...controls.map(k=>Math.round(65536*D[k])),...params.map(k=>Math.round(65536*P[k])),
 literal(['drums','bass','pluck','lead','amb','sparks'].map(l=>edits[l].reduce((w,v,i)=>w|((Math.round(v*20)&63)<<(6*i)),0)))
 ])).join(',\n')+'\n};\n');
