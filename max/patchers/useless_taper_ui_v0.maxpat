{
	"patcher": {
		"fileversion": 1,
		"appversion": {
			"major": 9,
			"minor": 0,
			"revision": 0,
			"architecture": "x64",
			"modernui": 1
		},
		"classnamespace": "box",
		"rect": [
			134,
			159,
			980,
			620
		],
		"openinpresentation": 1,
		"gridsize": [
			10,
			10
		],
		"boxes": [
			{
				"box": {
					"id": "dual-section-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						42,
						906,
						80,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						481.3792773485184,
						37.241376757621765,
						34,
						20
					],
					"text": "dual"
				}
			},
			{
				"box": {
					"id": "obj-14",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						801.5957389473915,
						219.6808494925499,
						70,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						299.3812644481659,
						405.90620827674866,
						70,
						20
					],
					"text": "T4",
					"textjustification": 1
				}
			},
			{
				"box": {
					"id": "obj-15",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						712.2340374588966,
						219.6808494925499,
						70,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						210.45909315347672,
						405.78623712062836,
						70,
						20
					],
					"text": "T3",
					"textjustification": 1
				}
			},
			{
				"box": {
					"id": "obj-11",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						622.8855623006821,
						219.90049403905869,
						70,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						120.45908457040787,
						405.78623712062836,
						70,
						20
					],
					"text": "T2",
					"textjustification": 1
				}
			},
			{
				"box": {
					"id": "mic-in",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"signal",
						"signal"
					],
					"patching_rect": [
						30,
						55,
						80,
						22
					],
					"text": "adc~ 1 2"
				}
			},
			{
				"box": {
					"id": "engine",
					"maxclass": "newobj",
					"numinlets": 3,
					"numoutlets": 3,
					"outlettype": [
						"signal",
						"signal",
						""
					],
					"patching_rect": [
						185,
						115,
						110,
						22
					],
					"text": "useless.taper~"
				}
			},
			{
				"box": {
					"id": "audio-out",
					"maxclass": "ezdac~",
					"numinlets": 2,
					"numoutlets": 0,
					"patching_rect": [
						185,
						215,
						45,
						45
					]
				}
			},
			{
				"box": {
					"id": "audio-status-switch",
					"maxclass": "newobj",
					"numinlets": 2,
					"numoutlets": 2,
					"outlettype": [
						"",
						"int"
					],
					"patching_rect": [
						235,
						305,
						105,
						22
					],
					"text": "adstatus switch"
				}
			},
			{
				"box": {
					"id": "mic-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						82,
						80,
						20
					],
					"text": "Mic input"
				}
			},
			{
				"box": {
					"id": "audio-autostart",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						185,
						180,
						80,
						22
					],
					"text": "loadbang"
				}
			},
			{
				"box": {
					"id": "audio-autostart-defer",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						185,
						245,
						80,
						22
					],
					"text": "deferlow"
				}
			},
			{
				"box": {
					"id": "audio-autostart-delay",
					"maxclass": "newobj",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						185,
						275,
						80,
						22
					],
					"text": "delay 500"
				}
			},
			{
				"box": {
					"id": "audio-autostart-on",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						185,
						305,
						35,
						22
					],
					"text": "1"
				}
			},
			{
				"box": {
					"id": "snapshot-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						115,
						455,
						68,
						22
					],
					"text": "snapshot"
				}
			},
			{
				"box": {
					"id": "snapshot-auto-load",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						30,
						455,
						80,
						22
					],
					"text": "loadmess 1"
				}
			},
			{
				"box": {
					"id": "snapshot-auto",
					"maxclass": "newobj",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						30,
						485,
						78,
						22
					],
					"text": "qmetro 100"
				}
			},
			{
					"box": {
						"filename": "useless_taper_timeline.js",
						"id": "timeline",
						"maxclass": "jsui",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"parameter_enable": 0,
						"patching_rect": [
							20.99246120452881,
							214.26994788646698,
							499,
							184.20859688520432
						],
					"presentation": 1,
					"presentation_rect": [
						20.99246120452881,
						214.26994788646698,
						499,
						184.20859688520432
					]
				}
			},
			{
				"box": {
					"id": "mic-meter-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						115,
						40,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						386.84303653240204,
						408.65850180387497,
						30,
						20
					],
					"text": "in"
				}
			},
			{
				"box": {
					"id": "mic-meter",
					"maxclass": "meter~",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"float"
					],
					"patching_rect": [
						75,
						110,
						100,
						16
					],
					"presentation": 1,
					"presentation_rect": [
						411.9194886684418,
						412.32822650671005,
						96,
						12
					]
				}
			},
			{
				"box": {
					"id": "out-meter-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						185,
						250,
						40,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						386.84303653240204,
						432.511712372303,
						30,
						20
					],
					"text": "out"
				}
			},
			{
				"box": {
					"id": "out-meter",
					"maxclass": "meter~",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"float"
					],
					"patching_rect": [
						230,
						250,
						100,
						16
					],
					"presentation": 1,
					"presentation_rect": [
						411.9194886684418,
						436.79305785894394,
						96,
						12
					]
				}
			},
			{
				"box": {
					"id": "play",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						360,
						40,
						45,
						22
					],
					"text": "play"
				}
			},
			{
				"box": {
					"id": "stop",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						415,
						40,
						45,
						22
					],
					"text": "stop"
				}
			},
			{
				"box": {
					"id": "rec-start",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						470,
						40,
						112,
						22
					],
					"text": "record"
				}
			},
			{
				"box": {
					"id": "reverse-toggle",
					"maxclass": "toggle",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"int"
					],
					"parameter_enable": 0,
					"patching_rect": [
						590,
						40,
						24,
						24
					],
					"svg": "",
					"varname": "reverse-toggle"
				}
			},
			{
				"box": {
					"id": "reverse-msg",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						620,
						40,
						100,
						22
					],
					"text": "prepend reverse"
				}
			},
			{
				"box": {
					"id": "reverse-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						590,
						15,
						40,
						20
					],
					"text": "rev"
				}
			},
			{
				"box": {
					"id": "speed-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						735,
						35,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						172,
						94,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "speed offset",
							"parameter_mmax": 100,
							"parameter_mmin": -100,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "speed",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "speed_offset"
				}
			},
			{
				"box": {
					"id": "speed-scale",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						790,
						40,
						427,
						22
					],
					"text": "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))"
				}
			},
			{
				"box": {
					"id": "speed-msg",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						925,
						70,
						95,
						22
					],
					"text": "prepend speed"
				}
			},
			{
				"box": {
					"id": "speed-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						735,
						90,
						90,
						22
					],
					"text": "loadmess 0."
				}
			},
			{
				"box": {
					"id": "split",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						360,
						85,
						48,
						22
					],
					"text": "split"
				}
			},
			{
				"box": {
					"id": "lift",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						415,
						85,
						42,
						22
					],
					"text": "lift"
				}
			},
			{
				"box": {
					"id": "drop",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						470,
						85,
						45,
						22
					],
					"text": "drop"
				}
			},
			{
				"box": {
					"id": "join",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						590,
						85,
						45,
						22
					],
					"text": "join"
				}
			},
			{
				"box": {
					"id": "reverse-region",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						590,
						120,
						98,
						22
					],
					"text": "reverse_region"
				}
			},
			{
				"box": {
					"id": "merge-drop",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						525,
						85,
						73,
						22
					],
					"text": "merge_drop"
				}
			},
			{
				"box": {
					"id": "undo",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						645,
						85,
						50,
						22
					],
					"text": "undo"
				}
			},
			{
				"box": {
					"id": "redo",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						705,
						85,
						50,
						22
					],
					"text": "redo"
				}
			},
			{
				"box": {
					"id": "bounce",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						765,
						85,
						62,
						22
					],
					"text": "bounce"
				}
			},
			{
				"box": {
					"id": "resample",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						835,
						85,
						74,
						22
					],
					"text": "resample"
				}
			},
			{
				"box": {
					"format": 6,
					"id": "grid-bpm",
					"maxclass": "flonum",
					"minimum": 1,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"bang"
					],
					"parameter_enable": 0,
					"patching_rect": [
						30,
						545,
						58,
						22
					]
				}
			},
			{
				"box": {
					"id": "grid-bpm-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						520,
						42,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						27.03378278017044,
						36.885244846343994,
						36,
						20
					],
					"text": "bpm"
				}
			},
			{
				"box": {
					"id": "grid-bars",
					"maxclass": "number",
					"minimum": 1,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"bang"
					],
					"parameter_enable": 0,
					"patching_rect": [
						100,
						545,
						48,
						22
					]
				}
			},
			{
				"box": {
					"id": "grid-bars-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						100,
						520,
						42,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						83.05404877662659,
						36.885244846343994,
						36,
						20
					],
					"text": "bars"
				}
			},
			{
				"box": {
					"id": "grid-division",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						545,
						48,
						22
					],
					"text": "1/16"
				}
			},
			{
				"box": {
					"id": "grid-pak",
					"maxclass": "newobj",
					"numinlets": 3,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						220,
						545,
						96,
						22
					],
					"text": "pak 120. 4 0"
				}
			},
			{
				"box": {
					"id": "grid-prepend",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						325,
						545,
						92,
						22
					],
					"text": "prepend grid"
				}
			},
			{
				"box": {
					"id": "grid-bpm-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						30,
						575,
						92,
						22
					],
					"text": "loadmess 120."
				}
			},
			{
				"box": {
					"id": "grid-bars-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						130,
						575,
						80,
						22
					],
					"text": "loadmess 4"
				}
			},
			{
				"box": {
					"id": "grid-mode-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						220,
						575,
						80,
						22
					],
					"text": "loadmess 0"
				}
			},
			{
				"box": {
					"id": "grid-division-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						310,
						575,
						88,
						22
					],
					"text": "loadmess 16"
				}
			},
			{
				"box": {
					"id": "grid-division-snap",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"patching_rect": [
						310,
						605,
						190,
						22
					],
					"saved_object_attributes": {
						"filename": "useless_taper_grid_division.js",
						"parameter_enable": 0
					},
					"text": "js useless_taper_grid_division.js"
				}
			},
			{
				"box": {
					"id": "prev-bar",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						430,
						545,
						92,
						22
					],
					"text": "<"
				}
			},
			{
				"box": {
					"id": "next-bar",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						530,
						545,
						88,
						22
					],
					"text": ">"
				}
			},
			{
				"box": {
					"id": "split-grid-beat",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						630,
						545,
						82,
						22
					],
					"text": "split grid"
				}
			},
			{
				"box": {
					"id": "split-grid-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						720,
						545,
						82,
						20
					],
					"text": "split grid"
				}
			},
			{
				"box": {
					"id": "prev-bar-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						430,
						605,
						38,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "next-bar-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						530,
						605,
						38,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "split-grid-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						630,
						605,
						38,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "prev-bar-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						430,
						575,
						92,
						22
					],
					"text": "jump_grid -1 2"
				}
			},
			{
				"box": {
					"id": "next-bar-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						530,
						575,
						88,
						22
					],
					"text": "jump_grid 1 2"
				}
			},
			{
				"box": {
					"id": "split-grid-store",
					"maxclass": "newobj",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						"int"
					],
					"patching_rect": [
						630,
						575,
						52,
						22
					],
					"text": "i 16"
				}
			},
			{
				"box": {
					"id": "split-grid-prepend",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						690,
						575,
						120,
						22
					],
					"text": "prepend split_grid"
				}
			},
			{
				"box": {
					"id": "save-button",
					"maxclass": "button",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"parameter_enable": 0,
					"patching_rect": [
						765,
						120,
						24,
						24
					]
				}
			},
			{
				"box": {
					"id": "grid-division-prepend",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						690,
						545,
						132,
						22
					],
					"text": "prepend grid_division"
				}
			},
			{
				"box": {
					"id": "save-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						795,
						122,
						48,
						20
					],
					"text": "Save"
				}
			},
			{
				"box": {
					"id": "save-dialog",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 3,
					"outlettype": [
						"",
						"",
						"bang"
					],
					"patching_rect": [
						765,
						150,
						112,
						22
					],
					"text": "savedialog utprj"
				}
			},
			{
				"box": {
					"id": "save-prepend",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						765,
						180,
						92,
						22
					],
					"text": "prepend save"
				}
			},
			{
				"box": {
					"id": "load-button",
					"maxclass": "button",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"parameter_enable": 0,
					"patching_rect": [
						875,
						120,
						24,
						24
					]
				}
			},
			{
				"box": {
					"id": "load-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						905,
						122,
						48,
						20
					],
					"text": "Load"
				}
			},
			{
				"box": {
					"id": "load-dialog",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"bang"
					],
					"patching_rect": [
						875,
						150,
						112,
						22
					],
					"text": "opendialog utprj"
				}
			},
			{
				"box": {
					"id": "load-prepend",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						875,
						180,
						92,
						22
					],
					"text": "prepend load"
				}
			},
			{
				"box": {
					"id": "import-button",
					"maxclass": "button",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"parameter_enable": 0,
					"patching_rect": [
						985,
						120,
						24,
						24
					]
				}
			},
			{
				"box": {
					"id": "import-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1015,
						122,
						58,
						20
					],
					"text": "Import"
				}
			},
			{
				"box": {
					"id": "import-dialog",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"bang"
					],
					"patching_rect": [
						985,
						150,
						90,
						22
					],
					"text": "opendialog",
					"varname": "import-dialog"
				}
			},
			{
				"box": {
					"id": "import-replace",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						985,
						180,
						125,
						22
					],
					"text": "prepend import_audio"
				}
			},
			{
				"box": {
					"id": "route",
					"maxclass": "newobj",
					"numinlets": 8,
					"numoutlets": 8,
					"outlettype": [
						"",
						"",
						"",
						"",
						"",
						"",
						"",
						""
					],
					"patching_rect": [
						345,
						180,
						339,
						22
					],
					"text": "route transport loop undo clipboard mixer take snapshot_done"
				}
			},
			{
				"box": {
					"id": "transport-view",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						345,
						230,
						300,
						22
					],
					"text": "0 0 0 0 0 1 1. 0"
				}
			},
			{
				"box": {
					"id": "loop-view",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						345,
						260,
						220,
						22
					],
					"text": "0 0 0"
				}
			},
			{
				"box": {
					"id": "undo-view",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						345,
						290,
						160,
						22
					],
					"text": "0 0"
				}
			},
			{
				"box": {
					"id": "clipboard-view",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						345,
						320,
						160,
						22
					],
					"text": "0 0"
				}
			},
			{
				"box": {
					"id": "take-view",
					"linecount": 2,
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						705,
						230,
						150,
						35
					],
					"text": "3 0 2 0 249344 3 0 249344 1"
				}
			},
			{
				"box": {
					"id": "title",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						20,
						160,
						20
					],
					"text": "Useless Taper v0"
				}
			},
			{
				"box": {
					"id": "section-edit",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						122,
						60,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						30.06756556034088,
						162.16215133666992,
						48,
						20
					],
					"text": "edit"
				}
			},
			{
				"box": {
					"id": "section-print",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						772,
						122,
						60,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						316.51276338100433,
						37.192553758621216,
						48,
						20
					],
					"text": "print"
				}
			},
			{
				"box": {
					"id": "section-project",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						552,
						80,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						144.4315511584282,
						35.16209697723389,
						70,
						20
					],
					"text": "project"
				}
			},
			{
				"box": {
					"id": "normalize-region",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						695,
						120,
						120,
						22
					],
					"text": "normalize_region 1."
				}
			},
			{
				"box": {
					"id": "section-mixer",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						360,
						650,
						70,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						31.03262221813202,
						405.6225049495697,
						70,
						20
					],
					"text": "T1",
					"textjustification": 1
				}
			},
			{
				"box": {
					"id": "track1-level-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						392,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						20.99246120452881,
						426.5060398578644,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								1
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t1 level",
							"parameter_mmax": 2,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "level",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t1_level"
				}
			},
			{
				"box": {
					"id": "track1-level-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						392,
						745,
						96,
						22
					],
					"text": "track_level 0 $1"
				}
			},
			{
				"box": {
					"id": "track1-pan-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						442,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						64.7675632238388,
						426.5060398578644,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t1 pan",
							"parameter_mmax": 1,
							"parameter_mmin": -1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "pan",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t1_pan"
				}
			},
			{
				"box": {
					"id": "track1-pan-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						442,
						775,
						90,
						22
					],
					"text": "track_pan 0 $1"
				}
			},
			{
				"box": {
					"id": "track1-mute-toggle",
					"maxclass": "toggle",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"int"
					],
					"parameter_enable": 0,
					"patching_rect": [
						492,
						683,
						24,
						24
					],
					"svg": ""
				}
			},
			{
				"box": {
					"id": "track1-mute-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						492,
						720,
						24,
						20
					],
					"text": "M"
				}
			},
			{
				"box": {
					"id": "track1-mute-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						492,
						805,
						95,
						22
					],
					"text": "track_mute 0 $1"
				}
			},
			{
				"box": {
					"id": "track2-level-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						547,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						109.68985277414322,
						426.5554698705673,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								1
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t2 level",
							"parameter_mmax": 2,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "level",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t2_level"
				}
			},
			{
				"box": {
					"id": "track2-level-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						547,
						745,
						96,
						22
					],
					"text": "track_level 1 $1"
				}
			},
			{
				"box": {
					"id": "track2-pan-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						597,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						155.45908790826797,
						426.5554698705673,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t2 pan",
							"parameter_mmax": 1,
							"parameter_mmin": -1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "pan",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t2_pan"
				}
			},
			{
				"box": {
					"id": "track2-pan-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						597,
						775,
						90,
						22
					],
					"text": "track_pan 1 $1"
				}
			},
			{
				"box": {
					"id": "track2-mute-toggle",
					"maxclass": "toggle",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"int"
					],
					"parameter_enable": 0,
					"patching_rect": [
						647,
						683,
						24,
						24
					],
					"svg": ""
				}
			},
			{
				"box": {
					"id": "track2-mute-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						647,
						720,
						24,
						20
					],
					"text": "M"
				}
			},
			{
				"box": {
					"id": "track2-mute-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						647,
						805,
						95,
						22
					],
					"text": "track_mute 1 $1"
				}
			},
			{
				"box": {
					"id": "track3-level-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						702,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						199.68986135721207,
						426.5554698705673,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								1
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t3 level",
							"parameter_mmax": 2,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "level",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t3_level"
				}
			},
			{
				"box": {
					"id": "track3-level-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						702,
						745,
						96,
						22
					],
					"text": "track_level 2 $1"
				}
			},
			{
				"box": {
					"id": "track3-pan-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						752,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						245.843711912632,
						426.5554698705673,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t3 pan",
							"parameter_mmax": 1,
							"parameter_mmin": -1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "pan",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t3_pan"
				}
			},
			{
				"box": {
					"id": "track3-pan-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						752,
						775,
						90,
						22
					],
					"text": "track_pan 2 $1"
				}
			},
			{
				"box": {
					"id": "track3-mute-toggle",
					"maxclass": "toggle",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"int"
					],
					"parameter_enable": 0,
					"patching_rect": [
						802,
						683,
						24,
						24
					],
					"svg": ""
				}
			},
			{
				"box": {
					"id": "track3-mute-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						802,
						720,
						24,
						20
					],
					"text": "M"
				}
			},
			{
				"box": {
					"id": "track3-mute-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						802,
						805,
						95,
						22
					],
					"text": "track_mute 2 $1"
				}
			},
			{
				"box": {
					"id": "track4-level-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						857,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						289.59533190727234,
						426.70131492614746,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								1
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t4 level",
							"parameter_mmax": 2,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "level",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t4_level"
				}
			},
			{
				"box": {
					"id": "track4-level-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						857,
						745,
						96,
						22
					],
					"text": "track_level 3 $1"
				}
			},
			{
				"box": {
					"id": "track4-pan-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						907,
						675,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						335.16108030080795,
						426.70131492614746,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "t4 pan",
							"parameter_mmax": 1,
							"parameter_mmin": -1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "pan",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "t4_pan"
				}
			},
			{
				"box": {
					"id": "track4-pan-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						907,
						775,
						90,
						22
					],
					"text": "track_pan 3 $1"
				}
			},
			{
				"box": {
					"id": "track4-mute-toggle",
					"maxclass": "toggle",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"int"
					],
					"parameter_enable": 0,
					"patching_rect": [
						957,
						683,
						24,
						24
					],
					"svg": ""
				}
			},
			{
				"box": {
					"id": "track4-mute-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						957,
						720,
						24,
						20
					],
					"text": "M"
				}
			},
			{
				"box": {
					"id": "track4-mute-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						957,
						805,
						95,
						22
					],
					"text": "track_mute 3 $1"
				}
			},
			{
				"box": {
					"id": "play-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						134,
						59,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						76.5,
						108,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "play-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "play",
							"parameter_type": 2
						}
					},
					"text": "play",
					"texton": "play",
					"varname": "play-live"
				}
			},
			{
				"box": {
					"id": "play-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						134,
						84,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "reverse-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						276,
						61,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						124,
						126.15507924556732,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "reverse-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "reverse",
							"parameter_type": 2
						}
					},
					"text": "reverse",
					"texton": "reverse",
					"varname": "reverse-live"
				}
			},
			{
				"box": {
					"id": "rec-start-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						30,
						59,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						27.03378278017044,
						126.15507924556732,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "rec-start-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "record",
							"parameter_type": 2
						}
					},
					"text": "record",
					"texton": "record",
					"varname": "rec-start-live"
				}
			},
			{
				"box": {
					"id": "rec-start-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						30,
						84,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "stop-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						200,
						59,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						76.5,
						126.15507924556732,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "stop-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "stop",
							"parameter_type": 2
						}
					},
					"text": "stop",
					"texton": "stop",
					"varname": "stop-live"
				}
			},
			{
				"box": {
					"id": "stop-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						200,
						84,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "split-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						30,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						30.06756556034088,
						188.17566311359406,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "split-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "split",
							"parameter_type": 2
						}
					},
					"text": "split",
					"texton": "split",
					"varname": "split-live"
				}
			},
			{
				"box": {
					"id": "split-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						30,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "split-grid-beat-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						96,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						378.90625,
						189.84375,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "split-grid-beat-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "grid cut",
							"parameter_type": 2
						}
					},
					"text": "grid cut",
					"texton": "grid cut",
					"varname": "split-grid-beat-live"
				}
			},
			{
				"box": {
					"id": "split-grid-beat-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						96,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "lift-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						206,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						79.05404877662659,
						188.17566311359406,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "lift-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "lift",
							"parameter_type": 2
						}
					},
					"text": "lift",
					"texton": "lift",
					"varname": "lift-live"
				}
			},
			{
				"box": {
					"id": "lift-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						206,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "drop-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						272,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						129.05404543876648,
						188.17566311359406,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "drop-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "drop",
							"parameter_type": 2
						}
					},
					"text": "drop",
					"texton": "drop",
					"varname": "drop-live"
				}
			},
			{
				"box": {
					"id": "drop-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						272,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "merge-drop-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						338,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						178.04052865505219,
						188.17566311359406,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "merge-drop-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "merge",
							"parameter_type": 2
						}
					},
					"text": "merge",
					"texton": "merge",
					"varname": "merge-drop-live"
				}
			},
			{
				"box": {
					"id": "merge-drop-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						338,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "join-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						438,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						229.05403876304626,
						188.17566311359406,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "join-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "join",
							"parameter_type": 2
						}
					},
					"text": "join",
					"texton": "join",
					"varname": "join-live"
				}
			},
			{
				"box": {
					"id": "join-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						438,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "reverse-region-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						504,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						279.05403542518616,
						188.17566311359406,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "reverse-region-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "rev reg",
							"parameter_type": 2
						}
					},
					"text": "rev reg",
					"texton": "rev reg",
					"varname": "reverse-region-live"
				}
			},
			{
				"box": {
					"id": "reverse-region-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						504,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "undo-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						636,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						229.05403876304626,
						164.66215133666992,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "undo-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "undo",
							"parameter_type": 2
						}
					},
					"text": "undo",
					"texton": "undo",
					"varname": "undo-live"
				}
			},
			{
				"box": {
					"id": "undo-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						636,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "redo-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						702,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						279.05403542518616,
						164.66215133666992,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "redo-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "redo",
							"parameter_type": 2
						}
					},
					"text": "redo",
					"texton": "redo",
					"varname": "redo-live"
				}
			},
			{
				"box": {
					"id": "redo-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						702,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "bounce-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						772,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						314.482306599617,
						64.09610611200333,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "bounce-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "bounce",
							"parameter_type": 2
						}
					},
					"text": "bounce",
					"texton": "bounce",
					"varname": "bounce-live"
				}
			},
			{
				"box": {
					"id": "bounce-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						772,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "resample-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						850,
						155,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						365.75134032964706,
						64.09610611200333,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "resample-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "resamp",
							"parameter_type": 2
						}
					},
					"text": "resamp",
					"texton": "resamp",
					"varname": "resample-live"
				}
			},
			{
				"box": {
					"id": "resample-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						850,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "normalize-region-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						636,
						189,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						414.48230308294296,
						64.09610611200333,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "normalize-region-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "norm",
							"parameter_type": 2
						}
					},
					"text": "norm",
					"texton": "norm",
					"varname": "normalize-region-live"
				}
			},
			{
				"box": {
					"id": "normalize-region-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						636,
						214,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "prev-bar-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						860,
						68,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						424.90625,
						189.8934182524681,
						24.172187447547913,
						14.900663495063782
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "prev-bar-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "<",
							"parameter_type": 2
						}
					},
					"text": "<",
					"texton": "<",
					"varname": "prev-bar-live"
				}
			},
			{
				"box": {
					"id": "prev-bar-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						860,
						93,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "next-bar-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						902,
						68,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						451.2122192084789,
						189.8934182524681,
						23.178809881210327,
						14.900663495063782
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "next-bar-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": ">",
							"parameter_type": 2
						}
					},
					"text": ">",
					"texton": ">",
					"varname": "next-bar-live"
				}
			},
			{
				"box": {
					"id": "next-bar-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						902,
						93,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "save-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						30,
						474,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						144.4315511584282,
						64.09610611200333,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "save-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "save",
							"parameter_type": 2
						}
					},
					"text": "save",
					"texton": "save",
					"varname": "save-live"
				}
			},
			{
				"box": {
					"id": "save-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						30,
						499,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "load-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						136,
						474,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						196.71581327915192,
						64.09610611200333,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "load-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "load",
							"parameter_type": 2
						}
					},
					"text": "load",
					"texton": "load",
					"varname": "load-live"
				}
			},
			{
				"box": {
					"id": "load-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						136,
						499,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "import-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						242,
						474,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						248.4924612045288,
						64.09610611200333,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "import-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "import",
							"parameter_type": 2
						}
					},
					"text": "import",
					"texton": "import",
					"varname": "import-live"
				}
			},
			{
				"box": {
					"id": "import-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						242,
						499,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "track1-mute-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						510,
						476,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						43.88402831554413,
						485.54218661785126,
						22,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track1-mute-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "M",
							"parameter_type": 2
						}
					},
					"text": "M",
					"texton": "M",
					"varname": "track1-mute-toggle-live"
				}
			},
			{
				"box": {
					"id": "track2-mute-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						645,
						476,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						133.92062431573868,
						485.7862447500229,
						22,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track2-mute-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "M",
							"parameter_type": 2
						}
					},
					"text": "M",
					"texton": "M",
					"varname": "track2-mute-toggle-live"
				}
			},
			{
				"box": {
					"id": "track3-mute-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						780,
						476,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						223.53601747751236,
						485.7862447500229,
						22,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track3-mute-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "M",
							"parameter_type": 2
						}
					},
					"text": "M",
					"texton": "M",
					"varname": "track3-mute-toggle-live"
				}
			},
			{
				"box": {
					"id": "track4-mute-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						915,
						476,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						312.83692169189453,
						486.02853095531464,
						22,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track4-mute-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "M",
							"parameter_type": 2
						}
					},
					"text": "M",
					"texton": "M",
					"varname": "track4-mute-toggle-live"
				}
			},
			{
				"box": {
					"id": "grid-bpm-live",
					"maxclass": "live.numbox",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						660,
						64,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						27.03378278017044,
						64.31381750106812,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								120
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "grid-bpm-live",
							"parameter_mmin": 1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "bpm",
							"parameter_type": 0,
							"parameter_unitstyle": 0
						}
					},
					"varname": "grid-bpm-live"
				}
			},
			{
				"box": {
					"id": "grid-bars-live",
					"maxclass": "live.numbox",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						730,
						64,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						83.05404877662659,
						64.31381750106812,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								4
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "grid-bars-live",
							"parameter_mmin": 1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "bar",
							"parameter_type": 0,
							"parameter_unitstyle": 0
						}
					},
					"varname": "grid-bars-live"
				}
			},
			{
				"box": {
					"id": "grid-division-live",
					"maxclass": "live.numbox",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						790,
						64,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_longname": "grid-division-live",
							"parameter_mmax": 64,
							"parameter_mmin": 1,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "div",
							"parameter_type": 0,
							"parameter_unitstyle": 0
						}
					},
					"varname": "grid-division-live"
				}
			},
			{
				"box": {
					"id": "grid-division-step-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						790,
						88,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "grid-division-step-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "div",
							"parameter_type": 2
						}
					},
					"text": "div",
					"texton": "div",
					"varname": "grid-division-step-live"
				}
			},
			{
				"box": {
					"id": "grid-division-step-live-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						790,
						112,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "grid-division-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						790,
						62,
						41,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						334.83692169189453,
						155.2085955440998,
						41,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"1/1",
								"1/2",
								"1/4",
								"1/8",
								"1/16",
								"1/32",
								"1/64"
							],
							"parameter_initial": [
								4
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "grid division",
							"parameter_mmax": 6,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "division",
							"parameter_steps": 7,
							"parameter_type": 2,
							"parameter_unitstyle": 9
						}
					},
					"triangle": 1,
					"varname": "grid_division_dial"
				}
			},
			{
				"box": {
					"id": "grid-division-index-to-denom",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						790,
						125,
						92,
						22
					],
					"text": "expr pow(2\\,$i1)"
				}
			},
			{
				"box": {
					"id": "obj-4",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						21.311474800109863,
						31.967212200164795,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						20.49180269241333,
						27.86885166168213,
						112.29507875442505,
						60.24589991569519
					]
				}
			},
			{
				"box": {
					"id": "obj-5",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						271.9745008945465,
						89.80891013145447,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						334.7280263900757,
						152.30125200748444,
						144.76987141370773,
						59.83263471722603
					]
				}
			},
			{
				"box": {
					"id": "obj-6",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						18.09524041414261,
						152.38097190856934,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						20.858896613121033,
						152.14724588394165,
						311.6564552783966,
						60.12270200252533
					]
				}
			},
			{
				"box": {
					"id": "obj-8",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						20.38834923505783,
						407.7669847011566,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						134.78688144683838,
						28.055498242378235,
						168.15285301208496,
						59.87260675430298
					]
				}
			},
			{
				"box": {
					"id": "obj-9",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						207.00635313987732,
						406.3693947792053,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						304.8376368880272,
						28.055498242378235,
						168.15285301208496,
						59.87260675430298
					]
				}
			},
			{
				"box": {
					"angle": 270,
					"grad1": [
						0.172549019607843,
						0.172549019607843,
						0.172549019607843,
						1
					],
					"grad2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"id": "obj-18",
					"maxclass": "panel",
					"mode": 1,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						379.0476676225662,
						399.04767018556595,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						381.3384494781494,
						401.0132420063019,
						137.74510657787323,
						60.29412138462067
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"id": "track1-solo-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						492,
						835,
						95,
						22
					],
					"text": "track_solo 0 $1"
				}
			},
			{
				"box": {
					"activebgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"bgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"id": "track1-solo-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						66,
						485.54218661785126,
						22,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						65.88402831554413,
						485.54218661785126,
						22,
						15
					],
					"saved_attribute_attributes": {
						"activebgoncolor": {
							"expression": ""
						},
						"bgoncolor": {
							"expression": ""
						},
						"textcolor": {
							"expression": ""
						},
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track1-solo-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "S",
							"parameter_type": 2
						}
					},
					"text": "S",
					"textcolor": [
						0,
						0,
						0,
						1
					],
					"texton": "S",
					"varname": "track1-solo-toggle-live"
				}
			},
			{
				"box": {
					"id": "track2-solo-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						647,
						835,
						95,
						22
					],
					"text": "track_solo 1 $1"
				}
			},
			{
				"box": {
					"activebgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"bgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"id": "track2-solo-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						156,
						485.7862447500229,
						22,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						155.92062431573868,
						485.7862447500229,
						22,
						15
					],
					"saved_attribute_attributes": {
						"activebgoncolor": {
							"expression": ""
						},
						"bgoncolor": {
							"expression": ""
						},
						"textcolor": {
							"expression": ""
						},
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track2-solo-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "S",
							"parameter_type": 2
						}
					},
					"text": "S",
					"textcolor": [
						0,
						0,
						0,
						1
					],
					"texton": "S",
					"varname": "track2-solo-toggle-live"
				}
			},
			{
				"box": {
					"id": "track3-solo-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						802,
						835,
						95,
						22
					],
					"text": "track_solo 2 $1"
				}
			},
			{
				"box": {
					"activebgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"bgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"id": "track3-solo-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						246,
						485.7862447500229,
						22,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						245.53601747751236,
						485.7862447500229,
						22,
						15
					],
					"saved_attribute_attributes": {
						"activebgoncolor": {
							"expression": ""
						},
						"bgoncolor": {
							"expression": ""
						},
						"textcolor": {
							"expression": ""
						},
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track3-solo-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "S",
							"parameter_type": 2
						}
					},
					"text": "S",
					"textcolor": [
						0,
						0,
						0,
						1
					],
					"texton": "S",
					"varname": "track3-solo-toggle-live"
				}
			},
			{
				"box": {
					"id": "track4-solo-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						957,
						835,
						95,
						22
					],
					"text": "track_solo 3 $1"
				}
			},
			{
				"box": {
					"activebgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"bgoncolor": [
						0,
						0.478,
						1,
						1
					],
					"id": "track4-solo-toggle-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						335,
						486.02853095531464,
						22,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						334.83692169189453,
						486.02853095531464,
						22,
						15
					],
					"saved_attribute_attributes": {
						"activebgoncolor": {
							"expression": ""
						},
						"bgoncolor": {
							"expression": ""
						},
						"textcolor": {
							"expression": ""
						},
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "track4-solo-toggle-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "S",
							"parameter_type": 2
						}
					},
					"text": "S",
					"textcolor": [
						0,
						0,
						0,
						1
					],
					"texton": "S",
					"varname": "track4-solo-toggle-live"
				}
			},
			{
				"box": {
					"angle": 270,
					"grad1": [
						0.172549019607843,
						0.172549019607843,
						0.172549019607843,
						1
					],
					"grad2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"id": "obj-7",
					"maxclass": "panel",
					"mode": 1,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						273.239440202713,
						151.40845268964767,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						21.795674085617065,
						400.40162122249603,
						87.81725579500198,
						108.88324490189552
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"angle": 270,
					"grad1": [
						0.172549019607843,
						0.172549019607843,
						0.172549019607843,
						1
					],
					"grad2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"id": "obj-10",
					"maxclass": "panel",
					"mode": 1,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						616.417900711298,
						214.42785730957985,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						111.61292988061905,
						400.40162122249603,
						87.81725579500198,
						108.88324490189552
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"angle": 270,
					"grad1": [
						0.172549019607843,
						0.172549019607843,
						0.172549019607843,
						1
					],
					"grad2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"id": "obj-12",
					"maxclass": "panel",
					"mode": 1,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						521.9858264923096,
						323.40426206588745,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						201.6129384636879,
						400.40162122249603,
						87.81725579500198,
						108.88324490189552
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"id": "dual-enable-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						125,
						906,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						482.06582832336426,
						63.95279461145401,
						30.573246002197266,
						15.286623001098633
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-enable-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "dual",
							"parameter_type": 2
						}
					},
					"text": "dual",
					"texton": "dual",
					"varname": "dual-enable-live"
				}
			},
			{
				"box": {
					"id": "dual-enable-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						180,
						906,
						65,
						22
					],
					"text": "dual $1"
				}
			},
			{
				"box": {
					"id": "dual-a-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						42,
						936,
						64,
						20
					],
					"text": "A"
				}
			},
			{
				"box": {
					"id": "dual-a-play-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						112,
						936,
						38,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						31.03262221813202,
						534.2777340114117,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-a-play-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "A play",
							"parameter_type": 2
						}
					},
					"text": "play",
					"texton": "play",
					"varname": "dual-a-play-live"
				}
			},
			{
				"box": {
					"id": "dual-a-play-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						936,
						120,
						22
					],
					"text": "machine_play A 1"
				}
			},
			{
				"box": {
					"id": "dual-a-rev-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						112,
						958,
						38,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						81.98198193311691,
						550.9444006681442,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-a-rev-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "A rev",
							"parameter_type": 2
						}
					},
					"text": "reverse",
					"texton": "reverse",
					"varname": "dual-a-rev-live"
				}
			},
			{
				"box": {
					"id": "dual-a-rev-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						966,
						130,
						22
					],
					"text": "machine_reverse A $1"
				}
			},
			{
				"box": {
					"id": "dual-a-speed-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						305,
						920,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						127.98198193311691,
						514.2162158936262,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "dual A speed offset",
							"parameter_mmax": 100,
							"parameter_mmin": -100,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "A spd",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "dual-a-speed-dial"
				}
			},
			{
				"box": {
					"id": "dual-a-speed-scale",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						360,
						920,
						427,
						22
					],
					"text": "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))"
				}
			},
			{
				"box": {
					"id": "dual-a-speed-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						790,
						920,
						125,
						22
					],
					"text": "machine_speed A $1"
				}
			},
			{
				"box": {
					"id": "dual-a-speed-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						305,
						980,
						90,
						22
					],
					"text": "loadmess 0."
				}
			},
			{
				"box": {
					"id": "dual-b-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						42,
						1016,
						64,
						20
					],
					"text": "B"
				}
			},
			{
				"box": {
					"id": "dual-b-play-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						112,
						1016,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						231.53601747751236,
						534.0450450628996,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-b-play-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "B play",
							"parameter_type": 2
						}
					},
					"text": "play",
					"texton": "play",
					"varname": "dual-b-play-live"
				}
			},
			{
				"box": {
					"id": "dual-b-play-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						1016,
						120,
						22
					],
					"text": "machine_play B 1"
				}
			},
			{
				"box": {
					"id": "dual-b-rev-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						112,
						1038,
						38,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						284.53601747751236,
						550.0450450628996,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-b-rev-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "B rev",
							"parameter_type": 2
						}
					},
					"text": "reverse",
					"texton": "reverse",
					"varname": "dual-b-rev-live"
				}
			},
			{
				"box": {
					"id": "dual-b-rev-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						1046,
						130,
						22
					],
					"text": "machine_reverse B $1"
				}
			},
			{
				"box": {
					"id": "dual-b-speed-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						305,
						1000,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						330.53601747751236,
						514.0450450628996,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "dual B speed offset",
							"parameter_mmax": 100,
							"parameter_mmin": -100,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "B spd",
							"parameter_type": 0,
							"parameter_unitstyle": 1
						}
					},
					"triangle": 1,
					"varname": "dual-b-speed-dial"
				}
			},
			{
				"box": {
					"id": "dual-b-speed-scale",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						360,
						1000,
						427,
						22
					],
					"text": "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))"
				}
			},
			{
				"box": {
					"id": "dual-b-speed-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						790,
						1000,
						125,
						22
					],
					"text": "machine_speed B $1"
				}
			},
			{
				"box": {
					"id": "dual-b-speed-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						305,
						1060,
						90,
						22
					],
					"text": "loadmess 0."
				}
			},
			{
				"box": {
					"angle": 270,
					"bgcolor": [
						0.08,
						0.075,
						0.065,
						1
					],
					"bordercolor": [
						0.32,
						0.25,
						0.18,
						1
					],
					"id": "dual-panel",
					"maxclass": "panel",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						30,
						900,
						610,
						172
					],
					"rounded": 0
				}
			},
			{
				"box": {
					"id": "obj-1",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						479,
						28,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						475,
						28,
						44.70490264892578,
						60
					]
				}
			},
			{
				"box": {
					"id": "dual-a-stop-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						990,
						120,
						22
					],
					"text": "machine_play A 0"
				}
			},
			{
				"box": {
					"id": "dual-b-record-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						112,
						1090,
						44,
						15
					],
					"text": "record",
					"texton": "record",
					"varname": "dual-b-record-live"
				}
			},
			{
				"box": {
					"id": "dual-b-stop-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						112,
						1112,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						231.53601747751236,
						550.0450450628996,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-b-stop-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "B stop",
							"parameter_type": 2
						}
					},
					"text": "stop",
					"texton": "stop",
					"varname": "dual-b-stop-live"
				}
			},
			{
				"box": {
					"id": "dual-b-stop-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						160,
						1112,
						120,
						22
					],
					"text": "machine_play B 0"
				}
			},
			{
				"box": {
					"id": "obj-19",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						92.03540563583374,
						99.11505222320557,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						20.49180269241333,
						90.11475157737732,
						202,
						59.88700497150421
					]
				}
			},
			{
				"box": {
					"id": "dual-a-stop-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						112,
						990,
						44,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						31.03262221813202,
						550.9444006681442,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-a-stop-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "stop",
							"parameter_type": 2
						}
					},
					"text": "stop",
					"texton": "stop",
					"varname": "dual-a-stop-live"
				}
			},
			{
				"box": {
					"activebgcolor": [
						0.262745098039216,
						0.262745098039216,
						0.262745098039216,
						1
					],
					"id": "dual-resync-b-to-a-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						545,
						920,
						58,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						280.53601747751236,
						533.0450450628996,
						52,
						15
					],
					"saved_attribute_attributes": {
						"activebgcolor": {
							"expression": ""
						},
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-resync-b-to-a-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "dual-resync-b-to-a-live",
							"parameter_type": 2
						}
					},
					"text": "sync B > A",
					"texton": "re B<-A",
					"varname": "dual-resync-b-to-a-live"
				}
			},
			{
				"box": {
					"id": "dual-resync-b-to-a-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						650,
						920,
						130,
						22
					],
					"text": "machine_resync B A"
				}
			},
			{
				"box": {
					"id": "dual-resync-a-to-b-live",
					"maxclass": "live.text",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						545,
						940,
						58,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						77.98198193311691,
						533.9444006681442,
						52,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "dual-resync-a-to-b-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "dual-resync-a-to-b-live",
							"parameter_type": 2
						}
					},
					"text": "sync A > B",
					"texton": "re A<-B",
					"varname": "dual-resync-a-to-b-live"
				}
			},
			{
				"box": {
					"id": "dual-resync-a-to-b-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						650,
						940,
						130,
						22
					],
					"text": "machine_resync A B"
				}
			},
			{
				"box": {
					"id": "dual-drift-b-ms-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						545,
						970,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						372.84303653240204,
						514.0450450628996,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "dual B drift offset ms",
							"parameter_mmax": 250,
							"parameter_mmin": -250,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "B drift",
							"parameter_type": 0,
							"parameter_unitstyle": 2
						}
					},
					"triangle": 1,
					"varname": "dual-drift-b-ms-dial"
				}
			},
			{
				"box": {
					"id": "dual-drift-b-to-a-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						650,
						970,
						165,
						22
					],
					"text": "machine_drift_ms B A $1"
				}
			},
			{
				"box": {
					"id": "dual-drift-a-ms-dial",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						545,
						1030,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						172,
						514.2162158936262,
						44,
						54
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "dual A drift offset ms",
							"parameter_mmax": 250,
							"parameter_mmin": -250,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "A drift",
							"parameter_type": 0,
							"parameter_unitstyle": 2
						}
					},
					"triangle": 1,
					"varname": "dual-drift-a-ms-dial"
				}
			},
			{
				"box": {
					"id": "dual-drift-a-to-b-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						650,
						1030,
						165,
						22
					],
					"text": "machine_drift_ms A B $1"
				}
			},
			{
				"box": {
					"id": "obj-17",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						87.11656820774078,
						90.79754996299744,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						22,
						511,
						200,
						60
					]
				}
			},
			{
				"box": {
					"id": "obj-20",
					"maxclass": "panel",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						201.3513512313366,
						511.2612609565258,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						224,
						511,
						192.84303653240204,
						60
					]
				}
			},
			{
				"box": {
					"id": "phase-print-ab",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						915,
						85,
						245,
						22
					],
					"text": "legacy_disabled"
				}
			},
			{
				"box": {
					"id": "phase-print-ba",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1135,
						85,
						245,
						22
					],
					"text": "legacy_disabled"
				}
			},
			{
				"box": {
					"id": "phase-print-ab-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						915,
						155,
						54,
						15
					],
					"text": "legacy",
					"texton": "legacy",
					"varname": "phase-print-ab-live"
				}
			},
			{
				"box": {
					"id": "phase-print-ba-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						977,
						155,
						54,
						15
					],
					"text": "legacy",
					"texton": "legacy",
					"varname": "phase-print-ba-live"
				}
			},
			{
				"box": {
					"id": "phase-print-ab-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						915,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "phase-print-ba-trigger",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						"bang"
					],
					"patching_rect": [
						977,
						180,
						32,
						22
					],
					"text": "t b"
				}
			},
			{
				"box": {
					"id": "phase-print-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1060,
						155,
						104,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						422.1789811551571,
						466.5369570553303,
						84,
						20
					],
					"text": "PHASE"
				}
			},
			{
				"box": {
					"id": "phase-print-ab-pack",
					"maxclass": "newobj",
					"numinlets": 6,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						915,
						118,
						190,
						22
					],
					"text": "pak i triangle 0.75 1.25 8000. 1."
				}
			},
			{
				"box": {
					"id": "phase-print-ba-pack",
					"maxclass": "newobj",
					"numinlets": 6,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1135,
						118,
						190,
						22
					],
					"text": "pak i triangle 0.75 1.25 8000. 1."
				}
			},
			{
				"box": {
					"bgcolor": [
						0.145098039215686,
						0.145098039215686,
						0.145098039215686,
						1
					],
					"bgfillcolor_angle": 270,
					"bgfillcolor_autogradient": 0,
					"bgfillcolor_color": [
						0.145098039215686,
						0.145098039215686,
						0.145098039215686,
						1
					],
					"bgfillcolor_color1": [
						0.262745098039216,
						0.262745098039216,
						0.262745098039216,
						1
					],
					"bgfillcolor_color2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"bgfillcolor_proportion": 0.5,
					"bgfillcolor_type": "color",
					"id": "phase-print-waveform",
					"items": [
						"triangle",
						",",
						"sine",
						",",
						"ramp_up",
						",",
						"ramp_down",
						",",
						"square"
					],
					"maxclass": "umenu",
					"numinlets": 1,
					"numoutlets": 3,
					"outlettype": [
						"int",
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						915,
						235,
						90,
						22
					],
					"presentation": 1,
					"presentation_rect": [
						422.1789811551571,
						487.28486612439156,
						67,
						22
					],
					"varname": "phase-print-waveform"
				}
			},
			{
				"box": {
					"id": "phase-print-value-a-live",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						1015,
						235,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						518,
						524,
						38,
						48
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								0.75
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "phase-print-value-a-live",
							"parameter_mmax": 4,
							"parameter_mmin": 0,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "min",
							"parameter_type": 0,
							"parameter_unitstyle": 0
						}
					},
					"varname": "phase-print-value-a-live",
					"triangle": 1
				}
			},
			{
				"box": {
					"id": "phase-print-value-b-live",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						1070,
						235,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						560,
						524,
						38,
						48
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								1.25
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "phase-print-value-b-live",
							"parameter_mmax": 4,
							"parameter_mmin": 0,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "max",
							"parameter_type": 0,
							"parameter_unitstyle": 0
						}
					},
					"varname": "phase-print-value-b-live",
					"triangle": 1
				}
			},
			{
				"box": {
					"id": "phase-print-cycle-live",
					"maxclass": "live.dial",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						"float"
					],
					"parameter_enable": 1,
					"patching_rect": [
						1125,
						235,
						44,
						54
					],
					"presentation": 1,
					"presentation_rect": [
						616,
						524,
						38,
						48
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_initial": [
								1
							],
							"parameter_initial_enable": 1,
							"parameter_longname": "phase-print-cycle-live",
							"parameter_mmax": 16,
							"parameter_mmin": 0.01,
							"parameter_modmode": 3,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "rate",
							"parameter_type": 0,
							"parameter_unitstyle": 0
						}
					},
					"varname": "phase-print-cycle-live",
					"triangle": 1
				}
			},
			{
				"box": {
					"id": "phase-print-waveform-default",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						915,
						265,
						104,
						22
					],
					"text": "loadmess triangle"
				}
			},
			{
				"box": {
					"angle": 270,
					"grad1": [
						0.172549019607843,
						0.172549019607843,
						0.172549019607843,
						1
					],
					"grad2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"id": "obj-3",
					"maxclass": "panel",
					"mode": 1,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						291.50944751501083,
						400.4717167317867,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						291.34382450580597,
						400.40162122249603,
						87.81725579500198,
						108.88324490189552
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"id": "phase-print-target-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1150,
						155,
						96,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						746,
						513,
						42,
						20
					],
					"text": "target"
				}
			},
			{
				"box": {
					"id": "phase-print-print-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						915,
						132,
						42,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						422,
						513,
						34,
						20
					],
					"text": "print"
				}
			},
			{
				"box": {
					"id": "phase-print-waveform-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						915,
						212,
						48,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						422,
						487,
						42,
						20
					],
					"text": "wave"
				}
			},
			{
				"box": {
					"id": "phase-print-from-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1015,
						212,
						48,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						518,
						510,
						32,
						14
					],
					"text": "min"
				}
			},
			{
				"box": {
					"id": "phase-print-to-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1070,
						212,
						42,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						560,
						510,
						32,
						14
					],
					"text": "max"
				}
			},
			{
				"box": {
					"id": "phase-print-cycle-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1125,
						212,
						58,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						616,
						510,
						36,
						14
					],
					"text": "rate"
				}
			},
			{
				"box": {
					"id": "phase-enable-live",
					"maxclass": "live.text",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"",
						""
					],
					"parameter_enable": 1,
					"patching_rect": [
						915,
						310,
						54,
						15
					],
					"presentation": 1,
					"presentation_rect": [
						423,
						532,
						44,
						15
					],
					"saved_attribute_attributes": {
						"valueof": {
							"parameter_enum": [
								"val1",
								"val2"
							],
							"parameter_longname": "phase-enable-live",
							"parameter_mmax": 1,
							"parameter_modmode": 0,
							"parameter_osc_name": "<default>",
							"parameter_shortname": "phase",
							"parameter_type": 2
						}
					},
					"text": "phase",
					"texton": "phase",
					"varname": "phase-enable-live"
				}
			},
			{
				"box": {
					"id": "phase-enable-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						980,
						310,
						110,
						22
					],
					"text": "phase_enable $1"
				}
			},
			{
				"box": {
					"id": "phase-assign-menu",
					"items": [
						"normal"
					],
					"maxclass": "umenu",
					"numinlets": 1,
					"numoutlets": 3,
					"outlettype": [
						"int",
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						915,
						335,
						80,
						22
					],
					"presentation": 1,
					"presentation_rect": [
						470,
						532,
						45,
						22
					],
					"varname": "phase-assign-menu"
				}
			},
			{
				"box": {
					"id": "phase-assign-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1005,
						335,
						110,
						22
					],
					"text": "phase_assign $1"
				}
			},
			{
				"box": {
					"id": "phase-waveform-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						915,
						295,
						130,
						22
					],
					"text": "phase_waveform $1"
				}
			},
			{
				"box": {
					"id": "phase-value-a-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1015,
						260,
						130,
						22
					],
					"text": "phase_value_a $1"
				}
			},
			{
				"box": {
					"id": "phase-value-b-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1070,
						285,
						130,
						22
					],
					"text": "phase_value_b $1"
				}
			},
			{
				"box": {
					"id": "phase-rate-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1125,
						310,
						130,
						22
					],
					"text": "phase_rate $1"
				}
			},
			{
				"box": {
					"id": "timeline-key",
					"maxclass": "newobj",
					"numinlets": 0,
					"numoutlets": 4,
					"outlettype": [
						"int",
						"int",
						"int",
						"int"
					],
					"patching_rect": [
						30,
						545,
						40,
						22
					],
					"text": "key"
				}
			},
			{
				"box": {
					"id": "timeline-key-pack",
					"maxclass": "newobj",
					"numinlets": 3,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						80,
						545,
						58,
						22
					],
					"text": "pack 0 0 0"
				}
			},
			{
				"box": {
					"id": "timeline-key-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						148,
						545,
						118,
						22
					],
					"text": "timeline_key $1 $2 $3"
				}
			},
			{
				"box": {
					"id": "timeline-keyup",
					"maxclass": "newobj",
					"numinlets": 0,
					"numoutlets": 4,
					"outlettype": [
						"int",
						"int",
						"int",
						"int"
					],
					"patching_rect": [
						30,
						575,
						50,
						22
					],
					"text": "keyup"
				}
			},
			{
				"box": {
					"id": "timeline-keyup-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						90,
						575,
						118,
						22
					],
					"text": "timeline_keyup $1"
				}
			},
			{
				"box": {
					"angle": 270,
					"grad1": [
						0.172549019607843,
						0.172549019607843,
						0.172549019607843,
						1
					],
					"grad2": [
						0.172137149796092,
						0.172137100044002,
						0.172137113045018,
						1
					],
					"id": "obj-13",
					"maxclass": "panel",
					"mode": 1,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						381.6037913262844,
						447.16983211040497,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						418.84303653240204,
						463.235285282135,
						100.64224767684937,
						108.08823323249817
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"angle": 270,
					"bgcolor": [
						0.117647058823529,
						0.117647058823529,
						0.117647058823529,
						1
					],
					"id": "obj-2",
					"maxclass": "panel",
					"mode": 0,
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						490,
						310,
						128,
						128
					],
					"presentation": 1,
					"presentation_rect": [
						14,
						22,
						512,
						559
					],
					"proportion": 0.5
				}
			},
			{
				"box": {
					"id": "phase-sync-menu",
					"items": [
						"free",
						",",
						"loop"
					],
					"maxclass": "umenu",
					"numinlets": 1,
					"numoutlets": 3,
					"outlettype": [
						"int",
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						1245,
						235,
						70,
						22
					],
					"presentation": 1,
					"presentation_rect": [
						662,
						532,
						52,
						22
					],
					"varname": "phase-sync-menu"
				}
			},
			{
				"box": {
					"id": "phase-sync-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1245,
						310,
						110,
						22
					],
					"text": "phase_sync $1"
				}
			},
			{
				"box": {
					"id": "phase-sync-label",
					"maxclass": "comment",
					"numinlets": 1,
					"numoutlets": 0,
					"patching_rect": [
						1245,
						212,
						48,
						20
					],
					"presentation": 1,
					"presentation_rect": [
						662,
						513,
						42,
						20
					],
					"text": "sync"
				}
			},
			{
				"box": {
					"id": "phase-assign-mode-select",
					"maxclass": "newobj",
					"numinlets": 1,
					"numoutlets": 2,
					"outlettype": [
						"bang",
						"bang"
					],
					"patching_rect": [
						250,
						906,
						55,
						22
					],
					"text": "sel 0 1"
				}
			},
			{
				"box": {
					"id": "phase-assign-normal-options",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						315,
						890,
						145,
						22
					],
					"text": "clear, append normal, set 0"
				}
			},
			{
				"box": {
					"id": "phase-assign-dual-options",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						315,
						920,
						145,
						22
					],
					"text": "clear, append A, append B, set 0"
				}
			},
			{
				"box": {
					"id": "phase-assign-normal-on-dual-off",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						470,
						890,
						120,
						22
					],
					"text": "phase_assign normal"
				}
			},
			{
				"box": {
					"id": "phase-assign-a-on-dual-on",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						470,
						920,
						100,
						22
					],
					"text": "phase_assign A"
				}
			},
			{
				"box": {
					"id": "phase-target-menu",
					"items": [
						"read_speed",
						",",
						"drift"
					],
					"maxclass": "umenu",
					"numinlets": 1,
					"numoutlets": 3,
					"outlettype": [
						"int",
						"",
						""
					],
					"parameter_enable": 0,
					"patching_rect": [
						1150,
						180,
						100,
						22
					],
					"presentation": 1,
					"presentation_rect": [
						746,
						532,
						80,
						22
					],
					"varname": "phase-target-menu"
				}
			},
			{
				"box": {
					"id": "phase-target-msg",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						1260,
						180,
						130,
						22
					],
					"text": "phase_target $1"
				}
			},
			{
				"box": {
					"id": "phase-target-normal-options",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						315,
						950,
						190,
						22
					],
					"text": "clear, append read_speed, set 0"
				}
			},
			{
				"box": {
					"id": "phase-target-dual-options",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						315,
						980,
						240,
						22
					],
					"text": "clear, append read_speed, append drift, set 0"
				}
			},
			{
				"box": {
					"id": "phase-target-speed-on-normal",
					"maxclass": "message",
					"numinlets": 2,
					"numoutlets": 1,
					"outlettype": [
						""
					],
					"patching_rect": [
						570,
						950,
						150,
						22
					],
					"text": "phase_target read_speed"
				}
			}
		],
		"lines": [
			{
				"patchline": {
					"destination": [
						"audio-autostart-defer",
						0
					],
					"source": [
						"audio-autostart",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"audio-autostart-delay",
						0
					],
					"source": [
						"audio-autostart-defer",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"audio-autostart-on",
						0
					],
					"source": [
						"audio-autostart-delay",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"audio-out",
						0
					],
					"order": 1,
					"source": [
						"audio-autostart-on",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"audio-status-switch",
						0
					],
					"order": 0,
					"source": [
						"audio-autostart-on",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"bounce",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"bounce-live-trigger",
						0
					],
					"source": [
						"bounce-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"bounce",
						0
					],
					"source": [
						"bounce-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"drop",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"drop-live-trigger",
						0
					],
					"source": [
						"drop-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"drop",
						0
					],
					"source": [
						"drop-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-a-play-msg",
						0
					],
					"source": [
						"dual-a-play-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-a-play-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-a-rev-msg",
						0
					],
					"source": [
						"dual-a-rev-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-a-rev-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-a-speed-dial",
						0
					],
					"source": [
						"dual-a-speed-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-a-speed-scale",
						0
					],
					"source": [
						"dual-a-speed-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-a-speed-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-a-speed-msg",
						0
					],
					"source": [
						"dual-a-speed-scale",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-a-stop-msg",
						0
					],
					"source": [
						"dual-a-stop-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-a-stop-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-b-play-msg",
						0
					],
					"source": [
						"dual-b-play-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-b-play-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-b-rev-msg",
						0
					],
					"source": [
						"dual-b-rev-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-b-rev-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-b-speed-dial",
						0
					],
					"source": [
						"dual-b-speed-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-b-speed-scale",
						0
					],
					"source": [
						"dual-b-speed-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-b-speed-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-b-speed-msg",
						0
					],
					"source": [
						"dual-b-speed-scale",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-b-stop-msg",
						0
					],
					"source": [
						"dual-b-stop-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-b-stop-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-drift-a-to-b-msg",
						0
					],
					"source": [
						"dual-drift-a-ms-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-drift-a-to-b-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-drift-b-to-a-msg",
						0
					],
					"source": [
						"dual-drift-b-ms-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-drift-b-to-a-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-enable-msg",
						0
					],
					"source": [
						"dual-enable-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-enable-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-resync-a-to-b-msg",
						0
					],
					"source": [
						"dual-resync-a-to-b-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-resync-a-to-b-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"dual-resync-b-to-a-msg",
						0
					],
					"source": [
						"dual-resync-b-to-a-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"dual-resync-b-to-a-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"audio-out",
						1
					],
					"source": [
						"engine",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"audio-out",
						0
					],
					"order": 1,
					"source": [
						"engine",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"out-meter",
						0
					],
					"order": 0,
					"source": [
						"engine",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"route",
						0
					],
					"order": 0,
					"source": [
						"engine",
						2
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline",
						0
					],
					"order": 1,
					"source": [
						"engine",
						2
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-pak",
						1
					],
					"source": [
						"grid-bars",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-bars-live",
						0
					],
					"source": [
						"grid-bars-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-pak",
						1
					],
					"source": [
						"grid-bars-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-pak",
						0
					],
					"source": [
						"grid-bpm",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-bpm-live",
						0
					],
					"source": [
						"grid-bpm-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-pak",
						0
					],
					"source": [
						"grid-bpm-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-division-snap",
						0
					],
					"source": [
						"grid-division",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-division-snap",
						0
					],
					"source": [
						"grid-division-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-division-index-to-denom",
						0
					],
					"source": [
						"grid-division-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-division-snap",
						0
					],
					"source": [
						"grid-division-index-to-denom",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"order": 0,
					"source": [
						"grid-division-prepend",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline",
						0
					],
					"order": 1,
					"source": [
						"grid-division-prepend",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-division",
						0
					],
					"source": [
						"grid-division-snap",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-division-prepend",
						0
					],
					"order": 0,
					"source": [
						"grid-division-snap",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-grid-store",
						1
					],
					"order": 1,
					"source": [
						"grid-division-snap",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-pak",
						2
					],
					"source": [
						"grid-mode-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"grid-prepend",
						0
					],
					"source": [
						"grid-pak",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"grid-prepend",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"import-dialog",
						0
					],
					"source": [
						"import-button",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"import-replace",
						0
					],
					"source": [
						"import-dialog",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"import-live-trigger",
						0
					],
					"source": [
						"import-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"import-dialog",
						0
					],
					"source": [
						"import-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"import-replace",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"join",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"join-live-trigger",
						0
					],
					"source": [
						"join-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"join",
						0
					],
					"source": [
						"join-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"lift",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"lift-live-trigger",
						0
					],
					"source": [
						"lift-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"lift",
						0
					],
					"source": [
						"lift-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"load-dialog",
						0
					],
					"source": [
						"load-button",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"load-prepend",
						0
					],
					"source": [
						"load-dialog",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"load-live-trigger",
						0
					],
					"source": [
						"load-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"load-dialog",
						0
					],
					"source": [
						"load-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"load-prepend",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"merge-drop",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"merge-drop-live-trigger",
						0
					],
					"source": [
						"merge-drop-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"merge-drop",
						0
					],
					"source": [
						"merge-drop-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						1
					],
					"source": [
						"mic-in",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"order": 0,
					"source": [
						"mic-in",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"mic-meter",
						0
					],
					"order": 1,
					"source": [
						"mic-in",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"next-bar-trigger",
						0
					],
					"source": [
						"next-bar",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"next-bar-live-trigger",
						0
					],
					"source": [
						"next-bar-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"next-bar",
						0
					],
					"source": [
						"next-bar-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"next-bar-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"next-bar-msg",
						0
					],
					"source": [
						"next-bar-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"normalize-region",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"normalize-region-live-trigger",
						0
					],
					"source": [
						"normalize-region-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"normalize-region",
						0
					],
					"source": [
						"normalize-region-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-assign-msg",
						0
					],
					"source": [
						"phase-assign-menu",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-assign-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-rate-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-enable-msg",
						0
					],
					"source": [
						"phase-enable-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-enable-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-rate-msg",
						0
					],
					"source": [
						"phase-print-cycle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-value-a-msg",
						0
					],
					"source": [
						"phase-print-value-a-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-value-b-msg",
						0
					],
					"source": [
						"phase-print-value-b-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-waveform-msg",
						0
					],
					"source": [
						"phase-print-waveform",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-waveform-msg",
						0
					],
					"source": [
						"phase-print-waveform-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-value-a-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-value-b-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-waveform-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"play",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"play-live-trigger",
						0
					],
					"source": [
						"play-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"play",
						0
					],
					"source": [
						"play-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"prev-bar-trigger",
						0
					],
					"source": [
						"prev-bar",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"prev-bar-live-trigger",
						0
					],
					"source": [
						"prev-bar-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"prev-bar",
						0
					],
					"source": [
						"prev-bar-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"prev-bar-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"prev-bar-msg",
						0
					],
					"source": [
						"prev-bar-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"rec-start",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"rec-start-live-trigger",
						0
					],
					"source": [
						"rec-start-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"rec-start",
						0
					],
					"source": [
						"rec-start-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"redo",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"redo-live-trigger",
						0
					],
					"source": [
						"redo-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"redo",
						0
					],
					"source": [
						"redo-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"resample",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"resample-live-trigger",
						0
					],
					"source": [
						"resample-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"resample",
						0
					],
					"source": [
						"resample-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"reverse-msg",
						0
					],
					"source": [
						"reverse-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"reverse-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"reverse-region",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"reverse-region-live-trigger",
						0
					],
					"source": [
						"reverse-region-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"reverse-region",
						0
					],
					"source": [
						"reverse-region-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"reverse-msg",
						0
					],
					"source": [
						"reverse-toggle",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"clipboard-view",
						1
					],
					"source": [
						"route",
						3
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"loop-view",
						1
					],
					"source": [
						"route",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"take-view",
						1
					],
					"source": [
						"route",
						5
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"transport-view",
						1
					],
					"source": [
						"route",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"undo-view",
						1
					],
					"source": [
						"route",
						2
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"save-dialog",
						0
					],
					"source": [
						"save-button",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"save-prepend",
						0
					],
					"source": [
						"save-dialog",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"save-live-trigger",
						0
					],
					"source": [
						"save-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"save-dialog",
						0
					],
					"source": [
						"save-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"save-prepend",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"snapshot-msg",
						0
					],
					"source": [
						"snapshot-auto",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"snapshot-auto",
						0
					],
					"source": [
						"snapshot-auto-load",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"snapshot-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"speed-dial",
						0
					],
					"source": [
						"speed-default",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"speed-scale",
						0
					],
					"source": [
						"speed-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"speed-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"speed-msg",
						0
					],
					"source": [
						"speed-scale",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"split",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-grid-trigger",
						0
					],
					"source": [
						"split-grid-beat",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-grid-beat-live-trigger",
						0
					],
					"source": [
						"split-grid-beat-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-grid-beat",
						0
					],
					"source": [
						"split-grid-beat-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"split-grid-prepend",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-grid-prepend",
						0
					],
					"source": [
						"split-grid-store",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-grid-store",
						0
					],
					"source": [
						"split-grid-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split-live-trigger",
						0
					],
					"source": [
						"split-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"split",
						0
					],
					"source": [
						"split-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"stop",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"stop-live-trigger",
						0
					],
					"source": [
						"stop-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"stop",
						0
					],
					"source": [
						"stop-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"timeline",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline-key-pack",
						2
					],
					"source": [
						"timeline-key",
						3
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline-key-pack",
						1
					],
					"source": [
						"timeline-key",
						2
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline-key-pack",
						0
					],
					"source": [
						"timeline-key",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline",
						0
					],
					"source": [
						"timeline-key-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline-key-msg",
						0
					],
					"source": [
						"timeline-key-pack",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline-keyup-msg",
						0
					],
					"source": [
						"timeline-keyup",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"timeline",
						0
					],
					"source": [
						"timeline-keyup-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track1-level-msg",
						0
					],
					"source": [
						"track1-level-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track1-level-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track1-mute-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track1-mute-msg",
						0
					],
					"source": [
						"track1-mute-toggle",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track1-mute-msg",
						0
					],
					"source": [
						"track1-mute-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track1-pan-msg",
						0
					],
					"source": [
						"track1-pan-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track1-pan-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track1-solo-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track1-solo-msg",
						0
					],
					"source": [
						"track1-solo-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track2-level-msg",
						0
					],
					"source": [
						"track2-level-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track2-level-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track2-mute-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track2-mute-msg",
						0
					],
					"source": [
						"track2-mute-toggle",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track2-mute-msg",
						0
					],
					"source": [
						"track2-mute-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track2-pan-msg",
						0
					],
					"source": [
						"track2-pan-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track2-pan-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track2-solo-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track2-solo-msg",
						0
					],
					"source": [
						"track2-solo-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track3-level-msg",
						0
					],
					"source": [
						"track3-level-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track3-level-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track3-mute-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track3-mute-msg",
						0
					],
					"source": [
						"track3-mute-toggle",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track3-mute-msg",
						0
					],
					"source": [
						"track3-mute-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track3-pan-msg",
						0
					],
					"source": [
						"track3-pan-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track3-pan-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track3-solo-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track3-solo-msg",
						0
					],
					"source": [
						"track3-solo-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track4-level-msg",
						0
					],
					"source": [
						"track4-level-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track4-level-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track4-mute-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track4-mute-msg",
						0
					],
					"source": [
						"track4-mute-toggle",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track4-mute-msg",
						0
					],
					"source": [
						"track4-mute-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track4-pan-msg",
						0
					],
					"source": [
						"track4-pan-dial",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track4-pan-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"track4-solo-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"track4-solo-msg",
						0
					],
					"source": [
						"track4-solo-toggle-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"undo",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"undo-live-trigger",
						0
					],
					"source": [
						"undo-live",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"undo",
						0
					],
					"source": [
						"undo-live-trigger",
						0
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"phase-sync-msg",
						0
					],
					"source": [
						"phase-sync-menu",
						1
					]
				}
			},
			{
				"patchline": {
					"destination": [
						"engine",
						0
					],
					"source": [
						"phase-sync-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"dual-enable-live",
						0
					],
					"destination": [
						"phase-assign-mode-select",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						0
					],
					"destination": [
						"phase-assign-normal-options",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						1
					],
					"destination": [
						"phase-assign-dual-options",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-normal-options",
						0
					],
					"destination": [
						"phase-assign-menu",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-dual-options",
						0
					],
					"destination": [
						"phase-assign-menu",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						0
					],
					"destination": [
						"phase-assign-normal-on-dual-off",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						1
					],
					"destination": [
						"phase-assign-a-on-dual-on",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-normal-on-dual-off",
						0
					],
					"destination": [
						"engine",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-a-on-dual-on",
						0
					],
					"destination": [
						"engine",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-target-menu",
						1
					],
					"destination": [
						"phase-target-msg",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-target-msg",
						0
					],
					"destination": [
						"engine",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						0
					],
					"destination": [
						"phase-target-normal-options",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						1
					],
					"destination": [
						"phase-target-dual-options",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-target-normal-options",
						0
					],
					"destination": [
						"phase-target-menu",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-target-dual-options",
						0
					],
					"destination": [
						"phase-target-menu",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-assign-mode-select",
						0
					],
					"destination": [
						"phase-target-speed-on-normal",
						0
					]
				}
			},
			{
				"patchline": {
					"source": [
						"phase-target-speed-on-normal",
						0
					],
					"destination": [
						"engine",
						0
					]
				}
			}
		],
		"originid": "pat-6",
		"parameters": {
			"bounce-live": [
				"bounce-live",
				"bounce",
				0
			],
			"drop-live": [
				"drop-live",
				"drop",
				0
			],
			"dual-a-play-live": [
				"dual-a-play-live",
				"A play",
				0
			],
			"dual-a-rev-live": [
				"dual-a-rev-live",
				"A rev",
				0
			],
			"dual-a-speed-dial": [
				"dual A speed offset",
				"A spd",
				0
			],
			"dual-a-stop-live": [
				"dual-a-stop-live",
				"stop",
				0
			],
			"dual-b-play-live": [
				"dual-b-play-live",
				"B play",
				0
			],
			"dual-b-rev-live": [
				"dual-b-rev-live",
				"B rev",
				0
			],
			"dual-b-speed-dial": [
				"dual B speed offset",
				"B spd",
				0
			],
			"dual-b-stop-live": [
				"dual-b-stop-live",
				"B stop",
				0
			],
			"dual-drift-a-ms-dial": [
				"dual A drift offset ms",
				"A drift",
				0
			],
			"dual-drift-b-ms-dial": [
				"dual B drift offset ms",
				"B drift",
				0
			],
			"dual-enable-live": [
				"dual-enable-live",
				"dual",
				0
			],
			"dual-resync-a-to-b-live": [
				"dual-resync-a-to-b-live",
				"dual-resync-a-to-b-live",
				0
			],
			"dual-resync-b-to-a-live": [
				"dual-resync-b-to-a-live",
				"dual-resync-b-to-a-live",
				0
			],
			"grid-bars-live": [
				"grid-bars-live",
				"bar",
				0
			],
			"grid-bpm-live": [
				"grid-bpm-live",
				"bpm",
				0
			],
			"grid-division-dial": [
				"grid division",
				"division",
				0
			],
			"grid-division-live": [
				"grid-division-live",
				"div",
				0
			],
			"grid-division-step-live": [
				"grid-division-step-live",
				"div",
				0
			],
			"import-live": [
				"import-live",
				"import",
				0
			],
			"join-live": [
				"join-live",
				"join",
				0
			],
			"lift-live": [
				"lift-live",
				"lift",
				0
			],
			"load-live": [
				"load-live",
				"load",
				0
			],
			"merge-drop-live": [
				"merge-drop-live",
				"merge",
				0
			],
			"next-bar-live": [
				"next-bar-live",
				">",
				0
			],
			"normalize-region-live": [
				"normalize-region-live",
				"norm",
				0
			],
			"phase-enable-live": [
				"phase-enable-live",
				"phase",
				0
			],
			"phase-print-cycle-live": [
				"phase-print-cycle-live",
				"rate",
				0
			],
			"phase-print-value-a-live": [
				"phase-print-value-a-live",
				"min",
				0
			],
			"phase-print-value-b-live": [
				"phase-print-value-b-live",
				"max",
				0
			],
			"play-live": [
				"play-live",
				"play",
				0
			],
			"prev-bar-live": [
				"prev-bar-live",
				"<",
				0
			],
			"rec-start-live": [
				"rec-start-live",
				"record",
				0
			],
			"redo-live": [
				"redo-live",
				"redo",
				0
			],
			"resample-live": [
				"resample-live",
				"resamp",
				0
			],
			"reverse-live": [
				"reverse-live",
				"reverse",
				0
			],
			"reverse-region-live": [
				"reverse-region-live",
				"rev reg",
				0
			],
			"save-live": [
				"save-live",
				"save",
				0
			],
			"speed-dial": [
				"speed offset",
				"speed",
				0
			],
			"split-grid-beat-live": [
				"split-grid-beat-live",
				"grid cut",
				0
			],
			"split-live": [
				"split-live",
				"split",
				0
			],
			"stop-live": [
				"stop-live",
				"stop",
				0
			],
			"track1-level-dial": [
				"t1 level",
				"level",
				0
			],
			"track1-mute-toggle-live": [
				"track1-mute-toggle-live",
				"M",
				0
			],
			"track1-pan-dial": [
				"t1 pan",
				"pan",
				0
			],
			"track1-solo-toggle-live": [
				"track1-solo-toggle-live",
				"S",
				0
			],
			"track2-level-dial": [
				"t2 level",
				"level",
				0
			],
			"track2-mute-toggle-live": [
				"track2-mute-toggle-live",
				"M",
				0
			],
			"track2-pan-dial": [
				"t2 pan",
				"pan",
				0
			],
			"track2-solo-toggle-live": [
				"track2-solo-toggle-live",
				"S",
				0
			],
			"track3-level-dial": [
				"t3 level",
				"level",
				0
			],
			"track3-mute-toggle-live": [
				"track3-mute-toggle-live",
				"M",
				0
			],
			"track3-pan-dial": [
				"t3 pan",
				"pan",
				0
			],
			"track3-solo-toggle-live": [
				"track3-solo-toggle-live",
				"S",
				0
			],
			"track4-level-dial": [
				"t4 level",
				"level",
				0
			],
			"track4-mute-toggle-live": [
				"track4-mute-toggle-live",
				"M",
				0
			],
			"track4-pan-dial": [
				"t4 pan",
				"pan",
				0
			],
			"track4-solo-toggle-live": [
				"track4-solo-toggle-live",
				"S",
				0
			],
			"undo-live": [
				"undo-live",
				"undo",
				0
			],
			"parameterbanks": {
				"0": {
					"index": 0,
					"name": "",
					"parameters": [
						"-",
						"-",
						"-",
						"-",
						"-",
						"-",
						"-",
						"-"
					]
				}
			},
			"inherited_shortname": 1
		},
		"dependency_cache": [
			{
				"name": "useless.taper~.mxo",
				"type": "iLaX"
			},
			{
				"name": "useless_taper_grid_division.js",
				"bootpath": "~/Desktop/useless-taper/max/patchers",
				"patcherrelativepath": ".",
				"type": "TEXT",
				"implicit": 1
			},
			{
				"name": "useless_taper_timeline.js",
				"bootpath": "~/Desktop/useless-taper/max/patchers",
				"patcherrelativepath": ".",
				"type": "TEXT",
				"implicit": 1
			}
		],
		"autosave": 0
	}
}
