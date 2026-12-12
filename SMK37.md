# GM-37 sull'M-Vave SMK-37 Pro

GM-37 è un firmware per la tastiera M-Vave SMK-37 Pro (va bene anche per la Starrykey 37 Play) ispirato a un
synth analogico semi-modulare monofonico del 2018. By Luxman, powered by Claude.

Nasce da XA347: stesso sequencer a 16 tracce, stessi comandi della tastiera, stesso installer. Il motore
sonoro è nuovo (`firmware/src/dsp/gr_synth.h`), con 128 preset originali (`tools/gen_gr_patches.py`).

**Stato: mai provato su una tastiera vera.** Prima di installarlo fai il backup completo della flash (kit
fm1-to-smk37, docs/02, sezione 3) e tieni a portata di mano il firmware originale M-Vave.

## Il motore

Per ogni traccia (canale MIDI) una **parte** con:

- **due oscillatori**: triangolo, dente di sega, quadra, impulso stretto; ottava da 32' a 2'; l'oscillatore 2
  scordato fino a una quinta in su o in giù, **hard sync** 2 → 1, e può staccarsi dalla tastiera (drone);
- **rumore bianco** e **mixer**, che spinto satura il filtro come sull'originale;
- **passa-alto** a un polo, poi il **filtro ladder a 4 poli** (risonanza fino all'autooscillazione, quantità
  d'inviluppo, inseguimento della tastiera);
- **un ADSR** per filtro e VCA;
- **LFO** con cinque onde: triangolo, quadra, dente di sega, rampa, sample & hold;
- **patch bay virtuale**: 4 cavi per parte, ognuno da una sorgente a una destinazione con il suo attenuatore
  (da -100 % a +100 %). Sorgenti: le 4 onde dell'LFO, S&H, inviluppo, tastiera, velocity, mod wheel, un valore
  casuale a ogni nota, l'oscillatore 2 e il rumore (questi due a frequenza audio: FM lineare). Destinazioni:
  pitch (tutti e due gli oscillatori), pitch dell'osc 1 o dell'osc 2, larghezza d'impulso, cutoff, passa-alto,
  risonanza, VCA, velocità dell'LFO, livelli del mixer, mandata della molla;
- **modi**: MONO (priorità all'ultima nota, glide, legato), DRONE (mono con il VCA sempre aperto: il suono
  resta dopo aver staccato la nota; lo chiudono STOP, un cambio di preset o il modo MONO) e POLY (fino a 16
  voci dalla stessa patch; quante ne usa lo decide VOICES in SETUP);
- **riverbero a molla** su tutto il mix: due molle con la dispersione (il "boing") e un leggero tremolio.

Arpeggiatore (tasto ARP) e sequencer restano quelli di XA347.

## I 128 preset

| Famiglia | Preset |
|---|---|
| Bass (1-8) | Nonna Bass, Round Sub, Saw Growl, Pulse Bass, Fifth Bass, Sync Bass, Rubber Bass, Deep Ladder |
| Lead (9-16) | Classic Lead, Fat Twin, Square Song, Reso Whistle, Fifth Lead, Pulse Lead, Glide Lead, Scream Lead |
| Sync FM (17-24) | Sync Sweep, Sync Stab, Sync Scream, Env Sync, FM Bell, FM Growl, FM Metal, Noise FM |
| Drone (25-32) | Low Drone, Fifth Drone, Dark Drone, S&H Drone, Wind Drone, Pulse Drone, Sync Drone, Abyss Drone |
| Techno (33-40) | Techno Stab, Detroit Bass, Warehouse, Berlin Pulse, Minimal Blip, Industrial, Pump Bass, Dub Stab |
| Acid (41-48) | Acid Line, Acid Square, Acid Scream, Acid Slide, Acid Sub, Acid Nasal, Acid Drive, Acid Wobble |
| Keys (49-56) | Poly Keys, Soft Keys, Poly Organ, Clav Pulse, Poly Brass, Bell Keys, Wurly Tri, Poly Stab |
| Pads (57-64) | Warm Pad, Slow Pad, PWM Pad, Fifth Pad, Dark Pad, Glass Pad, Swell Pad, Choir Tri |
| Plucks (65-72) | Saw Pluck, Pulse Pluck, Marimba, Kalimba, Wood Pluck, Harp Pluck, Spring Pluck, Fifth Pluck |
| Brass Str (73-80) | Mono Brass, Horn Swell, Brass Stab, Solo String, Cello Tri, Tuba, Fanfare, Bowed Saw |
| Perc (81-88) | Analog Kick, Deep Kick, Tom Low, Tom High, Snare Tone, Clap Noise, Hi-Hat, Cowbell |
| Spring (89-96) | Spring Drop, Surf Twang, Dub Spring, Spring Hit, Splash, Spring Pad, Boing, Cave |
| Cables (97-104) | S&H Filter, Noise Cutoff, Osc2 FM Cut, Env Pitch, Vel Bright, Random Pitch, Mod Wheel PW, Kb HPF |
| Arp (105-112) | Arp Saw, Arp Square, Arp Pluck, Arp Sync, Arp Tri, Arp Acid, Arp Bell, Arp Noise |
| FX (113-120) | Laser, Siren, Wind, Rain, Zap, Alarm, Ufo, Thunder |
| Antifa (121-128) | Bella Ciao, Partigiano, Staffetta, 25 Aprile, Liberazione, Brigata, Montagna, Resistenza |

La vera macchina non ha memorie: tutti i preset sono originali. I livelli sono bilanciati da
`tools/gr_level.sh`. La famiglia Antifa è dedicata alla Resistenza italiana.

## Comandi

| Controllo SMK-37 | In GM-37 |
|---|---|
| 27 tasti centrali (F3..G5) + 10 esterni | 37 note, con la dinamica della tastiera |
| Pad 1..16 | selezionano la traccia 1..16. Colore: arancio parte mono, blu poly, giallo batteria |
| ARP | arpeggiatore acceso / spento; tenuto premuto: latch |
| `>` | tenuto premuto: K5..K8 regolano l'arpeggiatore; toccato: la pagina resta |
| `<` | annulla / rifai, tenuto 1 s cancella la traccia; in registrazione a passi una pausa |
| Fader 1..4 | inviluppo: Attack, Decay, Sustain, Release (CC73, 75, 80, 72) |
| FADER BANK | i fader passano al **mixer**: osc 1, osc 2, rumore, molla (CC102..105; a metà corsa la patch com'è) |
| K1 | MASTER (volume) |
| K2 / K3 / K4 | traccia / preset / pitch bend a scatti |
| K5..K8 | risonanza, cutoff, velocità LFO, drive (64 = la patch com'è) |
| KNOB BANK | K5..K8 passano alle manopole della pagina |
| Pitch wheel / mod wheel | pitch bend (±2 semitoni) e CC1: un po' di vibrato; sui preset dove nessun cavo parte da MODW apre anche il cutoff (fino a 3 ottave), altrimenti va dove portano i cavi |
| PARA (EDIT) | pagina TRACK; premuto di nuovo scorre le sue 4 pagine |
| SEQ, SEQ PLAY, SEQ REC, OCTAVE- / + | come in XA347 |

### Le pagine della traccia (PARA ripetuto, manopole della pagina con KNOB BANK)

1. **FAMILY, PROGRAM, VOLUME, PAN**
2. **CHANNEL, SPRING** (mandata alla molla, 40 = quella del preset), **TRANSPOSE, VELOCITY**
3. **VOICE**: MODE (MONO / DRONE / POLY), GLIDE, LFO WAVE, HI-PASS
4. **PATCH BAY**: CABLE (1..4), FROM (sorgente), TO (destinazione), AMOUNT. Lo schermo mostra i 4 cavi.

Le modifiche di modo, cavi, glide, LFO e passa-alto valgono finché non cambi preset (o arriva CC121): non si
salvano ancora nella canzone.

## MIDI

Tutto si comanda anche via MIDI dall'USB:

| CC | Comando |
|---|---|
| 1 | mod wheel |
| 5 | glide (0 spento, 64 quello del preset, 127 lungo) |
| 16 | drive |
| 17 | livello osc 2 |
| 18 | FM lineare osc 2 → osc 1 |
| 19 | frequenza osc 2 (±7 semitoni) |
| 20..31 | patch bay: cavo n (0..3) = CC 20+3n sorgente, 21+3n destinazione, 22+3n quantità (64 = 0) |
| 71, 74 | risonanza, cutoff |
| 72, 73, 75, 80 | release, attack, decay, sustain |
| 76, 77 | velocità e profondità LFO |
| 79 | quantità d'inviluppo sul filtro |
| 81 | passa-alto |
| 86 | onda dell'LFO (0 tri, 1 quadra, 2 sega, 3 rampa, 4 S&H) |
| 87 | drone (≥ 64 acceso) |
| 91 | mandata alla molla |
| 102..105 | mixer: osc 1, osc 2, rumore, molla |
| 121 | tutto com'era nel preset |
| 123 | all notes off (chiude anche il drone) |
| 126 / 127 | mono / poly |

## Compilare, installare, tornare indietro

GitHub Actions compila `gm37.fwsc` (Pro e Starrykey), `gm37-elite.fwsc` e `gm37-mke.fwsc` a ogni push e li
mette negli artifact. Si installa come XA347: `python3 tools/fm1_install.py gm37.fwsc` o la pagina
`web/index.html` (anche su GitHub Pages, con l'emulatore che suona GM-37 nel browser). Per tornare al
firmware originale: M-UPGRADE di M-Vave con il pacchetto originale.

Le canzoni salvate con XA347 restano: si aprono con i suoni di GM-37 al posto di quelli di XA.

Non affiliato con Moog, Roland o M-Vave.
