@ Book 1's samples: The Broken Seal's, written by
@ tools/gs-book1/gen_music.py: do not edit.
	.macro synth waveform:req
	.4byte 1 << 30, 17140000, 0, 0
	.byte 0x80, \waveform
	.endm
	.macro synth_pulse duty:req, speed:req, depth:req, phase:req
	synth 0
	.byte \duty, \speed, \depth, \phase
	.balign 4
	.endm
	.macro synth_saw
	synth 1
	.balign 4
	.endm
	.macro synth_triangle
	synth 2
	.balign 4
	.endm
	.section .rodata
	.balign 4
	.balign 4
	.global Book1SoundSynthPulse0
Book1SoundSynthPulse0:
	synth_pulse 16, 240, 224, 128
	.balign 4
	.global Book1SoundSynthPulse1
Book1SoundSynthPulse1:
	synth_pulse 96, 32, 64, 128
	.balign 4
	.global Book1SoundSynthPulse2
Book1SoundSynthPulse2:
	synth_pulse 128, 64, 64, 64
	.balign 4
	.global Book1SoundSynthSaw
Book1SoundSynthSaw:
	synth_saw
	.balign 4
	.global Book1SoundSynthTriangle
Book1SoundSynthTriangle:
	synth_triangle
	.balign 4
	.global Book1SoundWaveBassDrum
Book1SoundWaveBassDrum:
	.incbin "games/book1/tbs/sound/direct_sound_samples/bass_drum.pcm8.bin"
	.balign 4
	.global Book1SoundWaveBrass
Book1SoundWaveBrass:
	.incbin "games/book1/tbs/sound/direct_sound_samples/brass.pcm8.bin"
	.balign 4
	.global Book1SoundWaveCelesta
Book1SoundWaveCelesta:
	.incbin "games/book1/tbs/sound/direct_sound_samples/celesta.pcm8.bin"
	.balign 4
	.global Book1SoundWaveChoir
Book1SoundWaveChoir:
	.incbin "games/book1/tbs/sound/direct_sound_samples/choir.pcm8.bin"
	.balign 4
	.global Book1SoundWaveClosedHiHat
Book1SoundWaveClosedHiHat:
	.incbin "games/book1/tbs/sound/direct_sound_samples/closed_hi_hat.pcm8.bin"
	.balign 4
	.global Book1SoundWaveCrashCymbal
Book1SoundWaveCrashCymbal:
	.incbin "games/book1/tbs/sound/direct_sound_samples/crash_cymbal.pcm8.bin"
	.balign 4
	.global Book1SoundWaveFingerBass
Book1SoundWaveFingerBass:
	.incbin "games/book1/tbs/sound/direct_sound_samples/finger_bass.pcm8.bin"
	.balign 4
	.global Book1SoundWaveFlute
Book1SoundWaveFlute:
	.incbin "games/book1/tbs/sound/direct_sound_samples/flute.pcm8.bin"
	.balign 4
	.global Book1SoundWaveHarp
Book1SoundWaveHarp:
	.incbin "games/book1/tbs/sound/direct_sound_samples/harp.pcm8.bin"
	.balign 4
	.global Book1SoundWaveNylonGuitar
Book1SoundWaveNylonGuitar:
	.incbin "games/book1/tbs/sound/direct_sound_samples/nylon_guitar.pcm8.bin"
	.balign 4
	.global Book1SoundWaveOboe
Book1SoundWaveOboe:
	.incbin "games/book1/tbs/sound/direct_sound_samples/oboe.pcm8.bin"
	.balign 4
	.global Book1SoundWavePanFlute
Book1SoundWavePanFlute:
	.incbin "games/book1/tbs/sound/direct_sound_samples/pan_flute.pcm8.bin"
	.balign 4
	.global Book1SoundWavePiccolo
Book1SoundWavePiccolo:
	.incbin "games/book1/tbs/sound/direct_sound_samples/piccolo.pcm8.bin"
	.balign 4
	.global Book1SoundWavePizzicatoStrings
Book1SoundWavePizzicatoStrings:
	.incbin "games/book1/tbs/sound/direct_sound_samples/pizzicato_strings.pcm8.bin"
	.balign 4
	.global Book1SoundWaveRideCymbal
Book1SoundWaveRideCymbal:
	.incbin "games/book1/tbs/sound/direct_sound_samples/ride_cymbal.pcm8.bin"
	.balign 4
	.global Book1SoundWaveSnare
Book1SoundWaveSnare:
	.incbin "games/book1/tbs/sound/direct_sound_samples/snare.pcm8.bin"
	.balign 4
	.global Book1SoundWaveStrings
Book1SoundWaveStrings:
	.incbin "games/book1/tbs/sound/direct_sound_samples/strings.pcm8.bin"
	.balign 4
	.global Book1SoundWaveTimpani
Book1SoundWaveTimpani:
	.incbin "games/book1/tbs/sound/direct_sound_samples/timpani.pcm8.bin"
	.balign 4
	.global Book1SoundWaveTom
Book1SoundWaveTom:
	.incbin "games/book1/tbs/sound/direct_sound_samples/tom.pcm8.bin"
	.balign 4
	.global Book1SoundWaveTrumpet
Book1SoundWaveTrumpet:
	.incbin "games/book1/tbs/sound/direct_sound_samples/trumpet.pcm8.bin"
	.balign 4
