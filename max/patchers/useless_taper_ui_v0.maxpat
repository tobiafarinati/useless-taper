{
	"patcher" : 	{
		"fileversion" : 1,
		"appversion" : 		{
			"major" : 9,
			"minor" : 0,
			"revision" : 0,
			"architecture" : "x64",
			"modernui" : 1
		}
,
		"classnamespace" : "box",
		"rect" : [ 134.0, 159.0, 980.0, 620.0 ],
		"openinpresentation" : 1,
		"gridsize" : [ 10.0, 10.0 ],
		"boxes" : [ 			{
				"box" : 				{
					"id" : "dual-section-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 42.0, 906.0, 80.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 481.379277348518372, 37.241376757621765, 34.0, 20.0 ],
					"text" : "dual"
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-14",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 801.59573894739151, 219.680849492549896, 70.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 299.381264448165894, 405.906208276748657, 70.0, 20.0 ],
					"text" : "T4",
					"textjustification" : 1
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-15",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 712.234037458896637, 219.680849492549896, 70.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 210.459093153476715, 405.786237120628357, 70.0, 20.0 ],
					"text" : "T3",
					"textjustification" : 1
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-11",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 622.885562300682068, 219.900494039058685, 70.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 120.459084570407867, 405.786237120628357, 70.0, 20.0 ],
					"text" : "T2",
					"textjustification" : 1
				}

			}
, 			{
				"box" : 				{
					"id" : "mic-in",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "signal", "signal" ],
					"patching_rect" : [ 30.0, 55.0, 80.0, 22.0 ],
					"text" : "adc~ 1 2"
				}

			}
, 			{
				"box" : 				{
					"id" : "engine",
					"maxclass" : "newobj",
					"numinlets" : 2,
					"numoutlets" : 3,
					"outlettype" : [ "signal", "signal", "" ],
					"patching_rect" : [ 185.0, 115.0, 110.0, 22.0 ],
					"text" : "useless.taper~"
				}

			}
, 			{
				"box" : 				{
					"id" : "audio-out",
					"maxclass" : "ezdac~",
					"numinlets" : 2,
					"numoutlets" : 0,
					"patching_rect" : [ 185.0, 215.0, 45.0, 45.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "audio-status-switch",
					"maxclass" : "newobj",
					"numinlets" : 2,
					"numoutlets" : 2,
					"outlettype" : [ "", "int" ],
					"patching_rect" : [ 235.0, 305.0, 105.0, 22.0 ],
					"text" : "adstatus switch"
				}

			}
, 			{
				"box" : 				{
					"id" : "mic-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 82.0, 80.0, 20.0 ],
					"text" : "Mic input"
				}

			}
, 			{
				"box" : 				{
					"id" : "audio-autostart",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 185.0, 180.0, 80.0, 22.0 ],
					"text" : "loadbang"
				}

			}
, 			{
				"box" : 				{
					"id" : "audio-autostart-defer",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 185.0, 245.0, 80.0, 22.0 ],
					"text" : "deferlow"
				}

			}
, 			{
				"box" : 				{
					"id" : "audio-autostart-delay",
					"maxclass" : "newobj",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 185.0, 275.0, 80.0, 22.0 ],
					"text" : "delay 500"
				}

			}
, 			{
				"box" : 				{
					"id" : "audio-autostart-on",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 185.0, 305.0, 35.0, 22.0 ],
					"text" : "1"
				}

			}
, 			{
				"box" : 				{
					"id" : "snapshot-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 115.0, 455.0, 68.0, 22.0 ],
					"text" : "snapshot"
				}

			}
, 			{
				"box" : 				{
					"id" : "snapshot-auto-load",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 30.0, 455.0, 80.0, 22.0 ],
					"text" : "loadmess 1"
				}

			}
, 			{
				"box" : 				{
					"id" : "snapshot-auto",
					"maxclass" : "newobj",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 30.0, 485.0, 78.0, 22.0 ],
					"text" : "qmetro 100"
				}

			}
, 			{
				"box" : 				{
					"filename" : "useless_taper_timeline.js",
					"id" : "timeline",
					"maxclass" : "jsui",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 20.992461204528809, 214.26994788646698, 499.0, 184.208596885204315 ],
					"presentation" : 1,
					"presentation_rect" : [ 20.992461204528809, 214.26994788646698, 499.0, 184.208596885204315 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "mic-meter-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 115.0, 40.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 386.843036532402039, 408.658501803874969, 30.0, 20.0 ],
					"text" : "in"
				}

			}
, 			{
				"box" : 				{
					"id" : "mic-meter",
					"maxclass" : "meter~",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "float" ],
					"patching_rect" : [ 75.0, 110.0, 100.0, 16.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 411.919488668441772, 412.328226506710052, 96.0, 12.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "out-meter-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 185.0, 250.0, 40.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 386.843036532402039, 432.511712372303009, 30.0, 20.0 ],
					"text" : "out"
				}

			}
, 			{
				"box" : 				{
					"id" : "play",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 360.0, 40.0, 45.0, 22.0 ],
					"text" : "play"
				}

			}
, 			{
				"box" : 				{
					"id" : "out-meter",
					"maxclass" : "meter~",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "float" ],
					"patching_rect" : [ 230.0, 250.0, 100.0, 16.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 411.919488668441772, 436.793057858943939, 96.0, 12.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "stop",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 415.0, 40.0, 45.0, 22.0 ],
					"text" : "stop"
				}

			}
, 			{
				"box" : 				{
					"id" : "rec-start",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 470.0, 40.0, 112.0, 22.0 ],
					"text" : "record"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-toggle",
					"maxclass" : "toggle",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "int" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 590.0, 40.0, 24.0, 24.0 ],
					"svg" : "",
					"varname" : "reverse-toggle"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-msg",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 620.0, 40.0, 100.0, 22.0 ],
					"text" : "prepend reverse"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 590.0, 15.0, 40.0, 20.0 ],
					"text" : "rev"
				}

			}
, 			{
				"box" : 				{
					"id" : "speed-scale",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 790.0, 40.0, 427.0, 22.0 ],
					"text" : "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))"
				}

			}
, 			{
				"box" : 				{
					"id" : "speed-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 735.0, 35.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 172.0, 94.0, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "speed offset",
							"parameter_mmax" : 100.0,
							"parameter_mmin" : -100.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "speed",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "speed_offset"
				}

			}
, 			{
				"box" : 				{
					"id" : "speed-msg",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 925.0, 70.0, 95.0, 22.0 ],
					"text" : "prepend speed"
				}

			}
, 			{
				"box" : 				{
					"id" : "speed-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 735.0, 90.0, 90.0, 22.0 ],
					"text" : "loadmess 0."
				}

			}
, 			{
				"box" : 				{
					"id" : "split",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 360.0, 85.0, 48.0, 22.0 ],
					"text" : "split"
				}

			}
, 			{
				"box" : 				{
					"id" : "lift",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 415.0, 85.0, 42.0, 22.0 ],
					"text" : "lift"
				}

			}
, 			{
				"box" : 				{
					"id" : "drop",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 470.0, 85.0, 45.0, 22.0 ],
					"text" : "drop"
				}

			}
, 			{
				"box" : 				{
					"id" : "join",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 590.0, 85.0, 45.0, 22.0 ],
					"text" : "join"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-region",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 590.0, 120.0, 98.0, 22.0 ],
					"text" : "reverse_region"
				}

			}
, 			{
				"box" : 				{
					"id" : "merge-drop",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 525.0, 85.0, 73.0, 22.0 ],
					"text" : "merge_drop"
				}

			}
, 			{
				"box" : 				{
					"id" : "undo",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 645.0, 85.0, 50.0, 22.0 ],
					"text" : "undo"
				}

			}
, 			{
				"box" : 				{
					"id" : "redo",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 705.0, 85.0, 50.0, 22.0 ],
					"text" : "redo"
				}

			}
, 			{
				"box" : 				{
					"id" : "bounce",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 765.0, 85.0, 62.0, 22.0 ],
					"text" : "bounce"
				}

			}
, 			{
				"box" : 				{
					"id" : "resample",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 835.0, 85.0, 74.0, 22.0 ],
					"text" : "resample"
				}

			}
, 			{
				"box" : 				{
					"format" : 6,
					"id" : "grid-bpm",
					"maxclass" : "flonum",
					"minimum" : 1.0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "bang" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 30.0, 545.0, 58.0, 22.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bars",
					"maxclass" : "number",
					"minimum" : 1,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "bang" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 100.0, 545.0, 48.0, 22.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bpm-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 520.0, 42.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 27.033782780170441, 36.885244846343994, 36.0, 20.0 ],
					"text" : "bpm"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 545.0, 48.0, 22.0 ],
					"text" : "1/16"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bars-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 100.0, 520.0, 42.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 83.054048776626587, 36.885244846343994, 36.0, 20.0 ],
					"text" : "bars"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-pak",
					"maxclass" : "newobj",
					"numinlets" : 3,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 220.0, 545.0, 96.0, 22.0 ],
					"text" : "pak 120. 4 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-prepend",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 325.0, 545.0, 92.0, 22.0 ],
					"text" : "prepend grid"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bpm-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 30.0, 575.0, 92.0, 22.0 ],
					"text" : "loadmess 120."
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bars-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 130.0, 575.0, 80.0, 22.0 ],
					"text" : "loadmess 4"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-mode-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 220.0, 575.0, 80.0, 22.0 ],
					"text" : "loadmess 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 310.0, 575.0, 88.0, 22.0 ],
					"text" : "loadmess 16"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-snap",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"patching_rect" : [ 310.0, 605.0, 190.0, 22.0 ],
					"saved_object_attributes" : 					{
						"filename" : "useless_taper_grid_division.js",
						"parameter_enable" : 0
					}
,
					"text" : "js useless_taper_grid_division.js"
				}

			}
, 			{
				"box" : 				{
					"id" : "prev-bar",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 430.0, 545.0, 92.0, 22.0 ],
					"text" : "<"
				}

			}
, 			{
				"box" : 				{
					"id" : "next-bar",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 530.0, 545.0, 88.0, 22.0 ],
					"text" : ">"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-beat",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 630.0, 545.0, 82.0, 22.0 ],
					"text" : "split grid"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 720.0, 545.0, 82.0, 20.0 ],
					"text" : "split grid"
				}

			}
, 			{
				"box" : 				{
					"id" : "prev-bar-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 430.0, 605.0, 38.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "next-bar-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 530.0, 605.0, 38.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 630.0, 605.0, 38.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "prev-bar-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 430.0, 575.0, 92.0, 22.0 ],
					"text" : "jump_grid -1 2"
				}

			}
, 			{
				"box" : 				{
					"id" : "next-bar-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 530.0, 575.0, 88.0, 22.0 ],
					"text" : "jump_grid 1 2"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-store",
					"maxclass" : "newobj",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "int" ],
					"patching_rect" : [ 630.0, 575.0, 52.0, 22.0 ],
					"text" : "i 16"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-prepend",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 690.0, 575.0, 120.0, 22.0 ],
					"text" : "prepend split_grid"
				}

			}
, 			{
				"box" : 				{
					"id" : "save-button",
					"maxclass" : "button",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 765.0, 120.0, 24.0, 24.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-prepend",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 690.0, 545.0, 132.0, 22.0 ],
					"text" : "prepend grid_division"
				}

			}
, 			{
				"box" : 				{
					"id" : "save-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 795.0, 122.0, 48.0, 20.0 ],
					"text" : "Save"
				}

			}
, 			{
				"box" : 				{
					"id" : "save-dialog",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 3,
					"outlettype" : [ "", "", "bang" ],
					"patching_rect" : [ 765.0, 150.0, 112.0, 22.0 ],
					"text" : "savedialog utprj"
				}

			}
, 			{
				"box" : 				{
					"id" : "save-prepend",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 765.0, 180.0, 92.0, 22.0 ],
					"text" : "prepend save"
				}

			}
, 			{
				"box" : 				{
					"id" : "load-button",
					"maxclass" : "button",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 875.0, 120.0, 24.0, 24.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "load-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 905.0, 122.0, 48.0, 20.0 ],
					"text" : "Load"
				}

			}
, 			{
				"box" : 				{
					"id" : "load-dialog",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "bang" ],
					"patching_rect" : [ 875.0, 150.0, 112.0, 22.0 ],
					"text" : "opendialog utprj"
				}

			}
, 			{
				"box" : 				{
					"id" : "load-prepend",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 875.0, 180.0, 92.0, 22.0 ],
					"text" : "prepend load"
				}

			}
, 			{
				"box" : 				{
					"id" : "import-button",
					"maxclass" : "button",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 985.0, 120.0, 24.0, 24.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "import-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1015.0, 122.0, 58.0, 20.0 ],
					"text" : "Import"
				}

			}
, 			{
				"box" : 				{
					"id" : "import-dialog",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "bang" ],
					"patching_rect" : [ 985.0, 150.0, 90.0, 22.0 ],
					"text" : "opendialog",
					"varname" : "import-dialog"
				}

			}
, 			{
				"box" : 				{
					"id" : "import-replace",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 985.0, 180.0, 125.0, 22.0 ],
					"text" : "prepend import_audio"
				}

			}
, 			{
				"box" : 				{
					"id" : "route",
					"maxclass" : "newobj",
					"numinlets" : 8,
					"numoutlets" : 8,
					"outlettype" : [ "", "", "", "", "", "", "", "" ],
					"patching_rect" : [ 345.0, 180.0, 339.0, 22.0 ],
					"text" : "route transport loop undo clipboard mixer take snapshot_done"
				}

			}
, 			{
				"box" : 				{
					"id" : "transport-view",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 345.0, 230.0, 300.0, 22.0 ],
					"text" : "24001 0 0 0 0 1 1. 3 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "loop-view",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 345.0, 260.0, 220.0, 22.0 ],
					"text" : "1 24001 72001"
				}

			}
, 			{
				"box" : 				{
					"id" : "undo-view",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 345.0, 290.0, 160.0, 22.0 ],
					"text" : "1 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "clipboard-view",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 345.0, 320.0, 160.0, 22.0 ],
					"text" : "0 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "take-view",
					"linecount" : 2,
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 705.0, 230.0, 150.0, 35.0 ],
					"text" : "5 0 0 87136 14864 3 87136 14864 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "title",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 20.0, 160.0, 20.0 ],
					"text" : "Useless Taper v0"
				}

			}
, 			{
				"box" : 				{
					"id" : "section-edit",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 122.0, 60.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 30.067565560340881, 162.162151336669922, 48.0, 20.0 ],
					"text" : "edit"
				}

			}
, 			{
				"box" : 				{
					"id" : "section-print",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 772.0, 122.0, 60.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 316.512763381004333, 37.192553758621216, 48.0, 20.0 ],
					"text" : "print"
				}

			}
, 			{
				"box" : 				{
					"id" : "normalize-region",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 695.0, 120.0, 120.0, 22.0 ],
					"text" : "normalize_region 1."
				}

			}
, 			{
				"box" : 				{
					"id" : "section-project",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 552.0, 80.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 144.431551158428192, 35.162096977233887, 70.0, 20.0 ],
					"text" : "project"
				}

			}
, 			{
				"box" : 				{
					"id" : "section-mixer",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 360.0, 650.0, 70.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 31.032622218132019, 405.622504949569702, 70.0, 20.0 ],
					"text" : "T1",
					"textjustification" : 1
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-level-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 392.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 20.992461204528809, 426.50603985786438, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 1 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t1 level",
							"parameter_mmax" : 2.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "level",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t1_level"
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-level-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 392.0, 745.0, 96.0, 22.0 ],
					"text" : "track_level 0 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-pan-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 442.0, 775.0, 90.0, 22.0 ],
					"text" : "track_pan 0 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-pan-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 442.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 64.767563223838806, 426.50603985786438, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t1 pan",
							"parameter_mmax" : 1.0,
							"parameter_mmin" : -1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "pan",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t1_pan"
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-mute-toggle",
					"maxclass" : "toggle",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "int" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 492.0, 683.0, 24.0, 24.0 ],
					"svg" : ""
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-mute-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 492.0, 720.0, 24.0, 20.0 ],
					"text" : "M"
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-mute-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 492.0, 805.0, 95.0, 22.0 ],
					"text" : "track_mute 0 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-level-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 547.0, 745.0, 96.0, 22.0 ],
					"text" : "track_level 1 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-level-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 547.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 109.689852774143219, 426.555469870567322, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 1 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t2 level",
							"parameter_mmax" : 2.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "level",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t2_level"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-pan-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 597.0, 775.0, 90.0, 22.0 ],
					"text" : "track_pan 1 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-pan-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 597.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 155.459087908267975, 426.555469870567322, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t2 pan",
							"parameter_mmax" : 1.0,
							"parameter_mmin" : -1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "pan",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t2_pan"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-mute-toggle",
					"maxclass" : "toggle",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "int" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 647.0, 683.0, 24.0, 24.0 ],
					"svg" : ""
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-mute-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 647.0, 720.0, 24.0, 20.0 ],
					"text" : "M"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-mute-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 647.0, 805.0, 95.0, 22.0 ],
					"text" : "track_mute 1 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-level-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 702.0, 745.0, 96.0, 22.0 ],
					"text" : "track_level 2 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-level-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 702.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 199.689861357212067, 426.555469870567322, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 1 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t3 level",
							"parameter_mmax" : 2.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "level",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t3_level"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-pan-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 752.0, 775.0, 90.0, 22.0 ],
					"text" : "track_pan 2 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-pan-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 752.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 245.843711912631989, 426.555469870567322, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t3 pan",
							"parameter_mmax" : 1.0,
							"parameter_mmin" : -1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "pan",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t3_pan"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-mute-toggle",
					"maxclass" : "toggle",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "int" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 802.0, 683.0, 24.0, 24.0 ],
					"svg" : ""
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-mute-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 802.0, 720.0, 24.0, 20.0 ],
					"text" : "M"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-mute-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 802.0, 805.0, 95.0, 22.0 ],
					"text" : "track_mute 2 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-level-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 857.0, 745.0, 96.0, 22.0 ],
					"text" : "track_level 3 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-level-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 857.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 289.595331907272339, 426.701314926147461, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 1 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t4 level",
							"parameter_mmax" : 2.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "level",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t4_level"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-pan-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 907.0, 775.0, 90.0, 22.0 ],
					"text" : "track_pan 3 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-pan-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 907.0, 675.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 335.161080300807953, 426.701314926147461, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "t4 pan",
							"parameter_mmax" : 1.0,
							"parameter_mmin" : -1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "pan",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "t4_pan"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-mute-toggle",
					"maxclass" : "toggle",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "int" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 957.0, 683.0, 24.0, 24.0 ],
					"svg" : ""
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-mute-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 957.0, 720.0, 24.0, 20.0 ],
					"text" : "M"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-mute-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 957.0, 805.0, 95.0, 22.0 ],
					"text" : "track_mute 3 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "play-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 134.0, 84.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "play-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 134.0, 59.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 76.5, 108.0, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "play-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "play",
							"parameter_type" : 2
						}

					}
,
					"text" : "play",
					"texton" : "play",
					"varname" : "play-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 276.0, 61.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 124.0, 126.155079245567322, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "reverse-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "reverse",
							"parameter_type" : 2
						}

					}
,
					"text" : "reverse",
					"texton" : "reverse",
					"varname" : "reverse-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "rec-start-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 30.0, 59.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 27.033782780170441, 126.155079245567322, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "rec-start-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "record",
							"parameter_type" : 2
						}

					}
,
					"text" : "record",
					"texton" : "record",
					"varname" : "rec-start-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "rec-start-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 30.0, 84.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "stop-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 200.0, 84.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "stop-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 200.0, 59.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 76.5, 126.155079245567322, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "stop-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "stop",
							"parameter_type" : 2
						}

					}
,
					"text" : "stop",
					"texton" : "stop",
					"varname" : "stop-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 30.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 30.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 30.067565560340881, 188.175663113594055, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "split-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "split",
							"parameter_type" : 2
						}

					}
,
					"text" : "split",
					"texton" : "split",
					"varname" : "split-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-beat-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 96.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "split-grid-beat-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 96.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 378.90625, 189.84375, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "split-grid-beat-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "grid cut",
							"parameter_type" : 2
						}

					}
,
					"text" : "grid cut",
					"texton" : "grid cut",
					"varname" : "split-grid-beat-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "lift-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 206.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "lift-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 206.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 79.054048776626587, 188.175663113594055, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "lift-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "lift",
							"parameter_type" : 2
						}

					}
,
					"text" : "lift",
					"texton" : "lift",
					"varname" : "lift-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "drop-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 272.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "drop-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 272.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 129.054045438766479, 188.175663113594055, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "drop-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "drop",
							"parameter_type" : 2
						}

					}
,
					"text" : "drop",
					"texton" : "drop",
					"varname" : "drop-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "merge-drop-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 338.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "merge-drop-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 338.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 178.040528655052185, 188.175663113594055, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "merge-drop-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "merge",
							"parameter_type" : 2
						}

					}
,
					"text" : "merge",
					"texton" : "merge",
					"varname" : "merge-drop-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "join-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 438.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "join-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 438.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 229.054038763046265, 188.175663113594055, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "join-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "join",
							"parameter_type" : 2
						}

					}
,
					"text" : "join",
					"texton" : "join",
					"varname" : "join-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-region-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 504.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "reverse-region-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 504.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 279.054035425186157, 188.175663113594055, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "reverse-region-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "rev reg",
							"parameter_type" : 2
						}

					}
,
					"text" : "rev reg",
					"texton" : "rev reg",
					"varname" : "reverse-region-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "undo-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 636.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "undo-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 636.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 229.054038763046265, 164.662151336669922, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "undo-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "undo",
							"parameter_type" : 2
						}

					}
,
					"text" : "undo",
					"texton" : "undo",
					"varname" : "undo-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "redo-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 702.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "redo-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 702.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 279.054035425186157, 164.662151336669922, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "redo-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "redo",
							"parameter_type" : 2
						}

					}
,
					"text" : "redo",
					"texton" : "redo",
					"varname" : "redo-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "bounce-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 772.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "bounce-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 772.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 314.482306599617004, 64.096106112003326, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "bounce-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "bounce",
							"parameter_type" : 2
						}

					}
,
					"text" : "bounce",
					"texton" : "bounce",
					"varname" : "bounce-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "resample-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 850.0, 180.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "resample-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 850.0, 155.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 365.751340329647064, 64.096106112003326, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "resample-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "resamp",
							"parameter_type" : 2
						}

					}
,
					"text" : "resamp",
					"texton" : "resamp",
					"varname" : "resample-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "normalize-region-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 636.0, 214.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "normalize-region-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 636.0, 189.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 414.482303082942963, 64.096106112003326, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "normalize-region-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "norm",
							"parameter_type" : 2
						}

					}
,
					"text" : "norm",
					"texton" : "norm",
					"varname" : "normalize-region-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "prev-bar-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 860.0, 93.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "prev-bar-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 860.0, 68.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 424.90625, 189.893418252468109, 24.172187447547913, 14.900663495063782 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "prev-bar-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "<",
							"parameter_type" : 2
						}

					}
,
					"text" : "<",
					"texton" : "<",
					"varname" : "prev-bar-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "next-bar-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 902.0, 93.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "next-bar-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 902.0, 68.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 451.212219208478928, 189.893418252468109, 23.178809881210327, 14.900663495063782 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "next-bar-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : ">",
							"parameter_type" : 2
						}

					}
,
					"text" : ">",
					"texton" : ">",
					"varname" : "next-bar-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "save-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 30.0, 499.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "save-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 30.0, 474.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 144.431551158428192, 64.096106112003326, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "save-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "save",
							"parameter_type" : 2
						}

					}
,
					"text" : "save",
					"texton" : "save",
					"varname" : "save-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "load-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 136.0, 499.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "load-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 136.0, 474.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 196.715813279151917, 64.096106112003326, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "load-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "load",
							"parameter_type" : 2
						}

					}
,
					"text" : "load",
					"texton" : "load",
					"varname" : "load-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "import-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 242.0, 499.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "import-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 242.0, 474.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 248.492461204528809, 64.096106112003326, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "import-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "import",
							"parameter_type" : 2
						}

					}
,
					"text" : "import",
					"texton" : "import",
					"varname" : "import-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-mute-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 510.0, 476.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 43.884028315544128, 485.542186617851257, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track1-mute-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "M",
							"parameter_type" : 2
						}

					}
,
					"text" : "M",
					"texton" : "M",
					"varname" : "track1-mute-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-mute-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 645.0, 476.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 133.920624315738678, 485.786244750022888, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track2-mute-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "M",
							"parameter_type" : 2
						}

					}
,
					"text" : "M",
					"texton" : "M",
					"varname" : "track2-mute-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-mute-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 780.0, 476.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 223.53601747751236, 485.786244750022888, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track3-mute-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "M",
							"parameter_type" : 2
						}

					}
,
					"text" : "M",
					"texton" : "M",
					"varname" : "track3-mute-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-mute-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 915.0, 476.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 312.836921691894531, 486.028530955314636, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track4-mute-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "M",
							"parameter_type" : 2
						}

					}
,
					"text" : "M",
					"texton" : "M",
					"varname" : "track4-mute-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bpm-live",
					"maxclass" : "live.numbox",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 660.0, 64.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 27.033782780170441, 64.313817501068115, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 120 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "grid-bpm-live",
							"parameter_mmin" : 1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "bpm",
							"parameter_type" : 0,
							"parameter_unitstyle" : 0
						}

					}
,
					"varname" : "grid-bpm-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-bars-live",
					"maxclass" : "live.numbox",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 730.0, 64.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 83.054048776626587, 64.313817501068115, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 4 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "grid-bars-live",
							"parameter_mmin" : 1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "bar",
							"parameter_type" : 0,
							"parameter_unitstyle" : 0
						}

					}
,
					"varname" : "grid-bars-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-live",
					"maxclass" : "live.numbox",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 790.0, 64.0, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_longname" : "grid-division-live",
							"parameter_mmax" : 64.0,
							"parameter_mmin" : 1.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "div",
							"parameter_type" : 0,
							"parameter_unitstyle" : 0
						}

					}
,
					"varname" : "grid-division-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-step-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 790.0, 88.0, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "grid-division-step-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "div",
							"parameter_type" : 2
						}

					}
,
					"text" : "div",
					"texton" : "div",
					"varname" : "grid-division-step-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-step-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 790.0, 112.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-index-to-denom",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 790.0, 125.0, 92.0, 22.0 ],
					"text" : "expr pow(2\\,$i1)"
				}

			}
, 			{
				"box" : 				{
					"id" : "grid-division-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 790.0, 62.0, 41.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 334.836921691894531, 155.208595544099808, 41.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" ],
							"parameter_initial" : [ 4 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "grid division",
							"parameter_mmax" : 6,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "division",
							"parameter_steps" : 7,
							"parameter_type" : 2,
							"parameter_unitstyle" : 9
						}

					}
,
					"triangle" : 1,
					"varname" : "grid_division_dial"
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-4",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 21.311474800109863, 31.967212200164795, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 20.49180269241333, 27.868851661682129, 112.295078754425049, 60.24589991569519 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-5",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 271.974500894546509, 89.808910131454468, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 334.728026390075684, 152.301252007484436, 144.769871413707733, 59.832634717226028 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-6",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 18.095240414142609, 152.380971908569336, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 20.858896613121033, 152.14724588394165, 311.656455278396606, 60.12270200252533 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-8",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 20.388349235057831, 407.766984701156616, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 134.786881446838379, 28.055498242378235, 168.152853012084961, 59.872606754302979 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-9",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 207.006353139877319, 406.369394779205322, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 304.837636888027191, 28.055498242378235, 168.152853012084961, 59.872606754302979 ]
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"grad1" : [ 0.172549019607843, 0.172549019607843, 0.172549019607843, 1 ],
					"grad2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"id" : "obj-18",
					"maxclass" : "panel",
					"mode" : 1,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 379.047667622566223, 399.047670185565948, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 381.338449478149414, 401.01324200630188, 137.74510657787323, 60.294121384620667 ],
					"proportion" : 0.5
				}

			}
, 			{
				"box" : 				{
					"id" : "track1-solo-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 492.0, 835.0, 95.0, 22.0 ],
					"text" : "track_solo 0 $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "track2-solo-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 647.0, 835.0, 95.0, 22.0 ],
					"text" : "track_solo 1 $1"
				}

			}
, 			{
				"box" : 				{
					"activebgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"bgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"id" : "track1-solo-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 66.0, 485.542186617851257, 22.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 65.884028315544128, 485.542186617851257, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"activebgoncolor" : 						{
							"expression" : ""
						}
,
						"bgoncolor" : 						{
							"expression" : ""
						}
,
						"textcolor" : 						{
							"expression" : ""
						}
,
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track1-solo-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "S",
							"parameter_type" : 2
						}

					}
,
					"text" : "S",
					"textcolor" : [ 0.0, 0.0, 0.0, 1.0 ],
					"texton" : "S",
					"varname" : "track1-solo-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "track3-solo-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 802.0, 835.0, 95.0, 22.0 ],
					"text" : "track_solo 2 $1"
				}

			}
, 			{
				"box" : 				{
					"activebgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"bgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"id" : "track2-solo-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 156.0, 485.786244750022888, 22.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 155.920624315738678, 485.786244750022888, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"activebgoncolor" : 						{
							"expression" : ""
						}
,
						"bgoncolor" : 						{
							"expression" : ""
						}
,
						"textcolor" : 						{
							"expression" : ""
						}
,
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track2-solo-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "S",
							"parameter_type" : 2
						}

					}
,
					"text" : "S",
					"textcolor" : [ 0.0, 0.0, 0.0, 1.0 ],
					"texton" : "S",
					"varname" : "track2-solo-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "track4-solo-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 957.0, 835.0, 95.0, 22.0 ],
					"text" : "track_solo 3 $1"
				}

			}
, 			{
				"box" : 				{
					"activebgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"bgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"id" : "track3-solo-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 246.0, 485.786244750022888, 22.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 245.53601747751236, 485.786244750022888, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"activebgoncolor" : 						{
							"expression" : ""
						}
,
						"bgoncolor" : 						{
							"expression" : ""
						}
,
						"textcolor" : 						{
							"expression" : ""
						}
,
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track3-solo-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "S",
							"parameter_type" : 2
						}

					}
,
					"text" : "S",
					"textcolor" : [ 0.0, 0.0, 0.0, 1.0 ],
					"texton" : "S",
					"varname" : "track3-solo-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"activebgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"bgoncolor" : [ 0.0, 0.478, 1.0, 1.0 ],
					"id" : "track4-solo-toggle-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 335.0, 486.028530955314636, 22.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 334.836921691894531, 486.028530955314636, 22.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"activebgoncolor" : 						{
							"expression" : ""
						}
,
						"bgoncolor" : 						{
							"expression" : ""
						}
,
						"textcolor" : 						{
							"expression" : ""
						}
,
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "track4-solo-toggle-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "S",
							"parameter_type" : 2
						}

					}
,
					"text" : "S",
					"textcolor" : [ 0.0, 0.0, 0.0, 1.0 ],
					"texton" : "S",
					"varname" : "track4-solo-toggle-live"
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"grad1" : [ 0.172549019607843, 0.172549019607843, 0.172549019607843, 1 ],
					"grad2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"id" : "obj-7",
					"maxclass" : "panel",
					"mode" : 1,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 273.239440202713013, 151.408452689647675, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 21.795674085617065, 400.401621222496033, 87.817255795001984, 108.883244901895523 ],
					"proportion" : 0.5
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"grad1" : [ 0.172549019607843, 0.172549019607843, 0.172549019607843, 1 ],
					"grad2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"id" : "obj-10",
					"maxclass" : "panel",
					"mode" : 1,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 616.417900711297989, 214.427857309579849, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 111.612929880619049, 400.401621222496033, 87.817255795001984, 108.883244901895523 ],
					"proportion" : 0.5
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"grad1" : [ 0.172549019607843, 0.172549019607843, 0.172549019607843, 1 ],
					"grad2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"id" : "obj-12",
					"maxclass" : "panel",
					"mode" : 1,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 521.98582649230957, 323.404262065887451, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 201.612938463687897, 400.401621222496033, 87.817255795001984, 108.883244901895523 ],
					"proportion" : 0.5
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-enable-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 180.0, 906.0, 65.0, 22.0 ],
					"text" : "dual $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-enable-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 125.0, 906.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 482.065828323364258, 63.95279461145401, 30.573246002197266, 15.286623001098633 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-enable-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "dual",
							"parameter_type" : 2
						}

					}
,
					"text" : "dual",
					"texton" : "dual",
					"varname" : "dual-enable-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 42.0, 936.0, 64.0, 20.0 ],
					"text" : "A"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-play-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 936.0, 120.0, 22.0 ],
					"text" : "machine_play A 1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-play-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 112.0, 936.0, 38.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 31.032622218132019, 534.277734011411667, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-a-play-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "A play",
							"parameter_type" : 2
						}

					}
,
					"text" : "play",
					"texton" : "play",
					"varname" : "dual-a-play-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-rev-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 966.0, 130.0, 22.0 ],
					"text" : "machine_reverse A $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-rev-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 112.0, 958.0, 38.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 81.981981933116913, 550.944400668144226, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-a-rev-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "A rev",
							"parameter_type" : 2
						}

					}
,
					"text" : "reverse",
					"texton" : "reverse",
					"varname" : "dual-a-rev-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-speed-scale",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 360.0, 920.0, 427.0, 22.0 ],
					"text" : "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-speed-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 305.0, 920.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 127.981981933116913, 514.216215893626213, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "dual A speed offset",
							"parameter_mmax" : 100.0,
							"parameter_mmin" : -100.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "A spd",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "dual-a-speed-dial"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-speed-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 790.0, 920.0, 125.0, 22.0 ],
					"text" : "machine_speed A $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-speed-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 305.0, 980.0, 90.0, 22.0 ],
					"text" : "loadmess 0."
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 42.0, 1016.0, 64.0, 20.0 ],
					"text" : "B"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-play-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 1016.0, 120.0, 22.0 ],
					"text" : "machine_play B 1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-play-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 112.0, 1016.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 231.53601747751236, 534.04504506289959, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-b-play-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "B play",
							"parameter_type" : 2
						}

					}
,
					"text" : "play",
					"texton" : "play",
					"varname" : "dual-b-play-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-rev-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 1046.0, 130.0, 22.0 ],
					"text" : "machine_reverse B $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-rev-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 112.0, 1038.0, 38.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 284.53601747751236, 550.04504506289959, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-b-rev-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "B rev",
							"parameter_type" : 2
						}

					}
,
					"text" : "reverse",
					"texton" : "reverse",
					"varname" : "dual-b-rev-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-speed-scale",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 360.0, 1000.0, 427.0, 22.0 ],
					"text" : "expr (($f1 < 0.) * (1. + ($f1 / 100.) * 0.75)) + (($f1 >= 0.) * (1. + ($f1 / 100.) * 3.))"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-speed-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 305.0, 1000.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 330.53601747751236, 514.04504506289959, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "dual B speed offset",
							"parameter_mmax" : 100.0,
							"parameter_mmin" : -100.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "B spd",
							"parameter_type" : 0,
							"parameter_unitstyle" : 1
						}

					}
,
					"triangle" : 1,
					"varname" : "dual-b-speed-dial"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-speed-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 790.0, 1000.0, 125.0, 22.0 ],
					"text" : "machine_speed B $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-speed-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 305.0, 1060.0, 90.0, 22.0 ],
					"text" : "loadmess 0."
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"bgcolor" : [ 0.08, 0.075, 0.065, 1 ],
					"bordercolor" : [ 0.32, 0.25, 0.18, 1.0 ],
					"id" : "dual-panel",
					"maxclass" : "panel",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 30.0, 900.0, 610.0, 172.0 ],
					"rounded" : 0
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-stop-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 990.0, 120.0, 22.0 ],
					"text" : "machine_play A 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-1",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 479.0, 28.0, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 475.0, 28.0, 44.704902648925781, 60.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-record-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 112.0, 1090.0, 44.0, 15.0 ],
					"text" : "record",
					"texton" : "record",
					"varname" : "dual-b-record-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-stop-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 160.0, 1112.0, 120.0, 22.0 ],
					"text" : "machine_play B 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-b-stop-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 112.0, 1112.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 231.53601747751236, 550.04504506289959, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-b-stop-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "B stop",
							"parameter_type" : 2
						}

					}
,
					"text" : "stop",
					"texton" : "stop",
					"varname" : "dual-b-stop-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-a-stop-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 112.0, 990.0, 44.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 31.032622218132019, 550.944400668144226, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-a-stop-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "stop",
							"parameter_type" : 2
						}

					}
,
					"text" : "stop",
					"texton" : "stop",
					"varname" : "dual-a-stop-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-resync-b-to-a-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 650.0, 920.0, 130.0, 22.0 ],
					"text" : "machine_resync B A"
				}

			}
, 			{
				"box" : 				{
					"activebgcolor" : [ 0.262745098039216, 0.262745098039216, 0.262745098039216, 1.0 ],
					"id" : "dual-resync-b-to-a-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 545.0, 920.0, 58.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 280.53601747751236, 533.04504506289959, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"activebgcolor" : 						{
							"expression" : ""
						}
,
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-resync-b-to-a-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "dual-resync-b-to-a-live",
							"parameter_type" : 2
						}

					}
,
					"text" : "sync B > A",
					"texton" : "re B<-A",
					"varname" : "dual-resync-b-to-a-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-resync-a-to-b-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 650.0, 940.0, 130.0, 22.0 ],
					"text" : "machine_resync A B"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-resync-a-to-b-live",
					"maxclass" : "live.text",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 545.0, 940.0, 58.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 77.981981933116913, 533.944400668144226, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "dual-resync-a-to-b-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "dual-resync-a-to-b-live",
							"parameter_type" : 2
						}

					}
,
					"text" : "sync A > B",
					"texton" : "re A<-B",
					"varname" : "dual-resync-a-to-b-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-drift-b-to-a-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 650.0, 970.0, 165.0, 22.0 ],
					"text" : "machine_drift_ms B A $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-drift-b-ms-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 545.0, 970.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 372.843036532402039, 514.04504506289959, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "dual B drift offset ms",
							"parameter_mmax" : 250.0,
							"parameter_mmin" : -250.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "B drift",
							"parameter_type" : 0,
							"parameter_unitstyle" : 2
						}

					}
,
					"triangle" : 1,
					"varname" : "dual-drift-b-ms-dial"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-drift-a-to-b-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 650.0, 1030.0, 165.0, 22.0 ],
					"text" : "machine_drift_ms A B $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "dual-drift-a-ms-dial",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 545.0, 1030.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 172.0, 514.216215893626213, 44.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "dual A drift offset ms",
							"parameter_mmax" : 250.0,
							"parameter_mmin" : -250.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "A drift",
							"parameter_type" : 0,
							"parameter_unitstyle" : 2
						}

					}
,
					"triangle" : 1,
					"varname" : "dual-drift-a-ms-dial"
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-17",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 87.116568207740784, 90.797549962997437, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 22.0, 511.0, 200.0, 60.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-20",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 201.351351231336594, 511.261260956525803, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 224.0, 511.0, 192.843036532402039, 60.0 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1060.0, 155.0, 104.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 422.178981155157089, 466.536957055330276, 84.0, 20.0 ],
					"text" : "PHASE"
				}

			}
, 			{
				"box" : 				{
					"bgcolor" : [ 0.145098039215686, 0.145098039215686, 0.145098039215686, 1 ],
					"bgfillcolor_angle" : 270,
					"bgfillcolor_autogradient" : 0,
					"bgfillcolor_color" : [ 0.145098039215686, 0.145098039215686, 0.145098039215686, 1 ],
					"bgfillcolor_color1" : [ 0.262745098039216, 0.262745098039216, 0.262745098039216, 1 ],
					"bgfillcolor_color2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"bgfillcolor_proportion" : 0.5,
					"bgfillcolor_type" : "color",
					"id" : "phase-print-waveform",
					"items" : [ "triangle", ",", "sine", ",", "ramp_up", ",", "ramp_down", ",", "square" ],
					"maxclass" : "umenu",
					"numinlets" : 1,
					"numoutlets" : 3,
					"outlettype" : [ "int", "", "" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 915.0, 235.0, 90.0, 22.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 422.178981155157089, 487.284866124391556, 67.0, 22.0 ],
					"varname" : "phase-print-waveform"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-value-a-live",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1015.0, 235.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 518.0, 524.0, 38.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 0.75 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "phase-print-value-a-live",
							"parameter_mmax" : 4.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "min",
							"parameter_type" : 0,
							"parameter_unitstyle" : 0
						}

					}
,
					"triangle" : 1,
					"varname" : "phase-print-value-a-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-value-b-live",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1070.0, 235.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 560.0, 524.0, 38.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 1.25 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "phase-print-value-b-live",
							"parameter_mmax" : 4.0,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "max",
							"parameter_type" : 0,
							"parameter_unitstyle" : 0
						}

					}
,
					"triangle" : 1,
					"varname" : "phase-print-value-b-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-waveform-default",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 915.0, 265.0, 104.0, 22.0 ],
					"text" : "loadmess triangle"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-cycle-live",
					"maxclass" : "live.dial",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "float" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1125.0, 235.0, 44.0, 54.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 616.0, 524.0, 38.0, 54.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_initial" : [ 1 ],
							"parameter_initial_enable" : 1,
							"parameter_longname" : "phase-print-cycle-live",
							"parameter_mmax" : 16.0,
							"parameter_mmin" : 0.01,
							"parameter_modmode" : 3,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "rate",
							"parameter_type" : 0,
							"parameter_unitstyle" : 0
						}

					}
,
					"triangle" : 1,
					"varname" : "phase-print-cycle-live"
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"grad1" : [ 0.172549019607843, 0.172549019607843, 0.172549019607843, 1 ],
					"grad2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"id" : "obj-3",
					"maxclass" : "panel",
					"mode" : 1,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 291.509447515010834, 400.471716731786728, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 291.343824505805969, 400.401621222496033, 87.817255795001984, 108.883244901895523 ],
					"proportion" : 0.5
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-target-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1150.0, 155.0, 96.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 746.0, 513.0, 42.0, 20.0 ],
					"text" : "target"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-print-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 915.0, 132.0, 42.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 422.0, 513.0, 34.0, 20.0 ],
					"text" : "print"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-waveform-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 915.0, 212.0, 48.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 422.0, 487.0, 42.0, 20.0 ],
					"text" : "wave"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-from-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1015.0, 212.0, 48.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 518.0, 510.0, 32.0, 20.0 ],
					"text" : "min"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-to-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1070.0, 212.0, 42.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 560.0, 510.0, 32.0, 20.0 ],
					"text" : "max"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-print-cycle-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1125.0, 212.0, 58.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 616.0, 510.0, 36.0, 20.0 ],
					"text" : "rate"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-enable-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 915.0, 310.0, 54.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 423.0, 532.0, 44.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "phase-enable-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "phase",
							"parameter_type" : 2
						}

					}
,
					"text" : "phase",
					"texton" : "phase",
					"varname" : "phase-enable-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-enable-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 980.0, 310.0, 110.0, 22.0 ],
					"text" : "phase_enable $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1005.0, 335.0, 110.0, 22.0 ],
					"text" : "phase_assign $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-menu",
					"items" : [ "A", ",", "B" ],
					"maxclass" : "umenu",
					"numinlets" : 1,
					"numoutlets" : 3,
					"outlettype" : [ "int", "", "" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 915.0, 335.0, 80.0, 22.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 470.0, 532.0, 45.0, 22.0 ],
					"varname" : "phase-assign-menu"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-waveform-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 915.0, 295.0, 130.0, 22.0 ],
					"text" : "phase_waveform $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-value-a-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1015.0, 260.0, 130.0, 22.0 ],
					"text" : "phase_value_a $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-value-b-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1070.0, 285.0, 130.0, 22.0 ],
					"text" : "phase_value_b $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-rate-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1125.0, 310.0, 130.0, 22.0 ],
					"text" : "phase_rate $1"
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"grad1" : [ 0.172549019607843, 0.172549019607843, 0.172549019607843, 1 ],
					"grad2" : [ 0.172137149796092, 0.172137100044002, 0.172137113045018, 1 ],
					"id" : "obj-13",
					"maxclass" : "panel",
					"mode" : 1,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 381.603791326284409, 447.169832110404968, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 418.843036532402039, 463.23528528213501, 100.642247676849365, 108.088233232498169 ],
					"proportion" : 0.5
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-sync-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1245.0, 310.0, 110.0, 22.0 ],
					"text" : "phase_sync $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-sync-menu",
					"items" : [ "free", ",", "loop" ],
					"maxclass" : "umenu",
					"numinlets" : 1,
					"numoutlets" : 3,
					"outlettype" : [ "int", "", "" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 1245.0, 235.0, 70.0, 22.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 662.0, 532.0, 52.0, 22.0 ],
					"varname" : "phase-sync-menu"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-mode-select",
					"maxclass" : "newobj",
					"numinlets" : 3,
					"numoutlets" : 3,
					"outlettype" : [ "bang", "bang", "" ],
					"patching_rect" : [ 250.0, 906.0, 55.0, 22.0 ],
					"text" : "sel 0 1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-sync-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1245.0, 212.0, 48.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 662.0, 513.0, 42.0, 20.0 ],
					"text" : "sync"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-normal-options",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 315.0, 890.0, 153.0, 22.0 ],
					"text" : "clear, append normal, set 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-dual-options",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 315.0, 920.0, 182.0, 22.0 ],
					"text" : "clear, append A, append B, set 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-normal-on-dual-off",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 470.0, 890.0, 123.0, 22.0 ],
					"text" : "phase_assign normal"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-assign-a-on-dual-on",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 470.0, 920.0, 100.0, 22.0 ],
					"text" : "phase_assign A"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-target-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1260.0, 180.0, 130.0, 22.0 ],
					"text" : "phase_target $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-target-menu",
					"items" : [ "read_speed", ",", "drift" ],
					"maxclass" : "umenu",
					"numinlets" : 1,
					"numoutlets" : 3,
					"outlettype" : [ "int", "", "" ],
					"parameter_enable" : 0,
					"patching_rect" : [ 1150.0, 180.0, 100.0, 22.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 746.0, 532.0, 80.0, 22.0 ],
					"varname" : "phase-target-menu"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-target-normal-options",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 315.0, 950.0, 190.0, 22.0 ],
					"text" : "clear, append read_speed, set 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-target-dual-options",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 315.0, 980.0, 250.0, 22.0 ],
					"text" : "clear, append read_speed, append drift, set 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "phase-target-speed-on-normal",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 570.0, 950.0, 150.0, 22.0 ],
					"text" : "phase_target read_speed"
				}

			}
, 			{
				"box" : 				{
					"id" : "timeline-key",
					"maxclass" : "newobj",
					"numinlets" : 0,
					"numoutlets" : 4,
					"outlettype" : [ "int", "int", "int", "int" ],
					"patching_rect" : [ 30.0, 545.0, 40.0, 22.0 ],
					"text" : "key"
				}

			}
, 			{
				"box" : 				{
					"id" : "timeline-key-pack",
					"maxclass" : "newobj",
					"numinlets" : 3,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 80.0, 545.0, 64.0, 22.0 ],
					"text" : "pack 0 0 0"
				}

			}
, 			{
				"box" : 				{
					"id" : "timeline-key-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 148.0, 545.0, 125.0, 22.0 ],
					"text" : "timeline_key $1 $2 $3"
				}

			}
, 			{
				"box" : 				{
					"id" : "timeline-keyup",
					"maxclass" : "newobj",
					"numinlets" : 0,
					"numoutlets" : 4,
					"outlettype" : [ "int", "int", "int", "int" ],
					"patching_rect" : [ 30.0, 575.0, 50.0, 22.0 ],
					"text" : "keyup"
				}

			}
, 			{
				"box" : 				{
					"id" : "timeline-keyup-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 90.0, 575.0, 118.0, 22.0 ],
					"text" : "timeline_keyup $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "mute-record",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 590.0, 40.0, 112.0, 22.0 ],
					"text" : "mute_record"
				}

			}
, 			{
				"box" : 				{
					"id" : "mute-record-live-trigger",
					"maxclass" : "newobj",
					"numinlets" : 1,
					"numoutlets" : 1,
					"outlettype" : [ "bang" ],
					"patching_rect" : [ 80.0, 84.0, 32.0, 22.0 ],
					"text" : "t b"
				}

			}
, 			{
				"box" : 				{
					"id" : "mute-record-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 80.0, 59.0, 58.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 26.858051031827927, 107.968619406223297, 44.351463496685028, 15.062761187553406 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "mute-record-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "mute rec",
							"parameter_type" : 2
						}

					}
,
					"text" : "m. rec",
					"texton" : "mute rec",
					"varname" : "mute-record-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "obj-19",
					"maxclass" : "panel",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 92.03540563583374, 99.115052223205566, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 20.49180269241333, 90.114751577377319, 202.0, 59.887004971504211 ]
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-section-label",
					"maxclass" : "comment",
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 1405.0, 155.0, 74.0, 20.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 835.0, 466.0, 74.0, 20.0 ],
					"text" : "ANALOG"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-color-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1405.0, 180.0, 52.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 835.0, 488.0, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "analog-color-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "color",
							"parameter_type" : 2
						}

					}
,
					"text" : "color",
					"texton" : "color",
					"varname" : "analog-color-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-color-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1405.0, 205.0, 150.0, 22.0 ],
					"text" : "analog_color $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-transport-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1465.0, 180.0, 52.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 892.0, 488.0, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "analog-transport-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "phys",
							"parameter_type" : 2
						}

					}
,
					"text" : "phys",
					"texton" : "phys",
					"varname" : "analog-transport-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-transport-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1465.0, 205.0, 150.0, 22.0 ],
					"text" : "analog_transport $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-wow-flutter-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1525.0, 180.0, 52.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 835.0, 508.0, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "analog-wow-flutter-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "wow",
							"parameter_type" : 2
						}

					}
,
					"text" : "wow",
					"texton" : "wow",
					"varname" : "analog-wow-flutter-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-wow-flutter-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1525.0, 205.0, 150.0, 22.0 ],
					"text" : "analog_wow_flutter $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-generation-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1585.0, 180.0, 52.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 892.0, 508.0, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "analog-generation-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "gen",
							"parameter_type" : 2
						}

					}
,
					"text" : "gen",
					"texton" : "gen",
					"varname" : "analog-generation-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-generation-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1585.0, 205.0, 150.0, 22.0 ],
					"text" : "analog_generation $1"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-noise-wear-live",
					"maxclass" : "live.text",
					"numinlets" : 1,
					"numoutlets" : 2,
					"outlettype" : [ "", "" ],
					"parameter_enable" : 1,
					"patching_rect" : [ 1645.0, 180.0, 52.0, 15.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 835.0, 528.0, 52.0, 15.0 ],
					"saved_attribute_attributes" : 					{
						"valueof" : 						{
							"parameter_enum" : [ "val1", "val2" ],
							"parameter_longname" : "analog-noise-wear-live",
							"parameter_mmax" : 1,
							"parameter_modmode" : 0,
							"parameter_osc_name" : "<default>",
							"parameter_shortname" : "wear",
							"parameter_type" : 2
						}

					}
,
					"text" : "wear",
					"texton" : "wear",
					"varname" : "analog-noise-wear-live"
				}

			}
, 			{
				"box" : 				{
					"id" : "analog-noise-wear-msg",
					"maxclass" : "message",
					"numinlets" : 2,
					"numoutlets" : 1,
					"outlettype" : [ "" ],
					"patching_rect" : [ 1645.0, 205.0, 150.0, 22.0 ],
					"text" : "analog_noise_wear $1"
				}

			}
, 			{
				"box" : 				{
					"angle" : 270.0,
					"bgcolor" : [ 0.117647058823529, 0.117647058823529, 0.117647058823529, 1 ],
					"id" : "obj-2",
					"maxclass" : "panel",
					"mode" : 0,
					"numinlets" : 1,
					"numoutlets" : 0,
					"patching_rect" : [ 490.0, 310.0, 128.0, 128.0 ],
					"presentation" : 1,
					"presentation_rect" : [ 14.0, 22.0, 512.0, 559.0 ],
					"proportion" : 0.5
				}

			}
 ],
		"lines" : [ 			{
				"patchline" : 				{
					"destination" : [ "audio-autostart-defer", 0 ],
					"source" : [ "audio-autostart", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "audio-autostart-delay", 0 ],
					"source" : [ "audio-autostart-defer", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "audio-autostart-on", 0 ],
					"source" : [ "audio-autostart-delay", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "audio-out", 0 ],
					"order" : 1,
					"source" : [ "audio-autostart-on", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "audio-status-switch", 0 ],
					"order" : 0,
					"source" : [ "audio-autostart-on", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "bounce", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "bounce-live-trigger", 0 ],
					"source" : [ "bounce-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "bounce", 0 ],
					"source" : [ "bounce-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "drop", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "drop-live-trigger", 0 ],
					"source" : [ "drop-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "drop", 0 ],
					"source" : [ "drop-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-a-play-msg", 0 ],
					"source" : [ "dual-a-play-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-a-play-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-a-rev-msg", 0 ],
					"source" : [ "dual-a-rev-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-a-rev-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-a-speed-dial", 0 ],
					"source" : [ "dual-a-speed-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-a-speed-scale", 0 ],
					"source" : [ "dual-a-speed-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-a-speed-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-a-speed-msg", 0 ],
					"source" : [ "dual-a-speed-scale", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-a-stop-msg", 0 ],
					"source" : [ "dual-a-stop-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-a-stop-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-b-play-msg", 0 ],
					"source" : [ "dual-b-play-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-b-play-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-b-rev-msg", 0 ],
					"source" : [ "dual-b-rev-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-b-rev-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-b-speed-dial", 0 ],
					"source" : [ "dual-b-speed-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-b-speed-scale", 0 ],
					"source" : [ "dual-b-speed-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-b-speed-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-b-speed-msg", 0 ],
					"source" : [ "dual-b-speed-scale", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-b-stop-msg", 0 ],
					"source" : [ "dual-b-stop-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-b-stop-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-drift-a-to-b-msg", 0 ],
					"source" : [ "dual-drift-a-ms-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-drift-a-to-b-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-drift-b-to-a-msg", 0 ],
					"source" : [ "dual-drift-b-ms-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-drift-b-to-a-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-enable-msg", 0 ],
					"order" : 1,
					"source" : [ "dual-enable-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-mode-select", 0 ],
					"order" : 0,
					"source" : [ "dual-enable-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-enable-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-resync-a-to-b-msg", 0 ],
					"source" : [ "dual-resync-a-to-b-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-resync-a-to-b-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "dual-resync-b-to-a-msg", 0 ],
					"source" : [ "dual-resync-b-to-a-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "dual-resync-b-to-a-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "audio-out", 1 ],
					"source" : [ "engine", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "audio-out", 0 ],
					"order" : 1,
					"source" : [ "engine", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "out-meter", 0 ],
					"order" : 0,
					"source" : [ "engine", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "route", 0 ],
					"order" : 0,
					"source" : [ "engine", 2 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline", 0 ],
					"order" : 1,
					"source" : [ "engine", 2 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-pak", 1 ],
					"source" : [ "grid-bars", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-bars-live", 0 ],
					"source" : [ "grid-bars-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-pak", 1 ],
					"source" : [ "grid-bars-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-pak", 0 ],
					"source" : [ "grid-bpm", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-bpm-live", 0 ],
					"source" : [ "grid-bpm-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-pak", 0 ],
					"source" : [ "grid-bpm-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-division-snap", 0 ],
					"source" : [ "grid-division", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-division-snap", 0 ],
					"source" : [ "grid-division-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-division-index-to-denom", 0 ],
					"source" : [ "grid-division-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-division-snap", 0 ],
					"source" : [ "grid-division-index-to-denom", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"order" : 0,
					"source" : [ "grid-division-prepend", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline", 0 ],
					"order" : 1,
					"source" : [ "grid-division-prepend", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-division", 0 ],
					"source" : [ "grid-division-snap", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-division-prepend", 0 ],
					"order" : 0,
					"source" : [ "grid-division-snap", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-grid-store", 1 ],
					"order" : 1,
					"source" : [ "grid-division-snap", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-pak", 2 ],
					"source" : [ "grid-mode-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "grid-prepend", 0 ],
					"source" : [ "grid-pak", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "grid-prepend", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "import-dialog", 0 ],
					"source" : [ "import-button", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "import-replace", 0 ],
					"source" : [ "import-dialog", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "import-live-trigger", 0 ],
					"source" : [ "import-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "import-dialog", 0 ],
					"source" : [ "import-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "import-replace", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "join", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "join-live-trigger", 0 ],
					"source" : [ "join-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "join", 0 ],
					"source" : [ "join-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "lift", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "lift-live-trigger", 0 ],
					"source" : [ "lift-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "lift", 0 ],
					"source" : [ "lift-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "load-dialog", 0 ],
					"source" : [ "load-button", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "load-prepend", 0 ],
					"source" : [ "load-dialog", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "load-live-trigger", 0 ],
					"source" : [ "load-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "load-dialog", 0 ],
					"source" : [ "load-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "load-prepend", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "merge-drop", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "merge-drop-live-trigger", 0 ],
					"source" : [ "merge-drop-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "merge-drop", 0 ],
					"source" : [ "merge-drop-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 1 ],
					"source" : [ "mic-in", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"order" : 0,
					"source" : [ "mic-in", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "mic-meter", 0 ],
					"order" : 1,
					"source" : [ "mic-in", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "mute-record", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "mute-record-live-trigger", 0 ],
					"source" : [ "mute-record-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "mute-record", 0 ],
					"source" : [ "mute-record-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "next-bar-trigger", 0 ],
					"source" : [ "next-bar", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "next-bar-live-trigger", 0 ],
					"source" : [ "next-bar-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "next-bar", 0 ],
					"source" : [ "next-bar-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "next-bar-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "next-bar-msg", 0 ],
					"source" : [ "next-bar-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "normalize-region", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "normalize-region-live-trigger", 0 ],
					"source" : [ "normalize-region-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "normalize-region", 0 ],
					"source" : [ "normalize-region-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-assign-a-on-dual-on", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-menu", 0 ],
					"source" : [ "phase-assign-dual-options", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-msg", 0 ],
					"source" : [ "phase-assign-menu", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-a-on-dual-on", 0 ],
					"order" : 0,
					"source" : [ "phase-assign-mode-select", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-dual-options", 0 ],
					"order" : 2,
					"source" : [ "phase-assign-mode-select", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-normal-on-dual-off", 0 ],
					"order" : 1,
					"source" : [ "phase-assign-mode-select", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-normal-options", 0 ],
					"order" : 3,
					"source" : [ "phase-assign-mode-select", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-target-dual-options", 0 ],
					"order" : 1,
					"source" : [ "phase-assign-mode-select", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-target-normal-options", 0 ],
					"order" : 2,
					"source" : [ "phase-assign-mode-select", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-target-speed-on-normal", 0 ],
					"order" : 0,
					"source" : [ "phase-assign-mode-select", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-assign-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-assign-normal-on-dual-off", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-assign-menu", 0 ],
					"source" : [ "phase-assign-normal-options", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-enable-msg", 0 ],
					"source" : [ "phase-enable-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-enable-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-rate-msg", 0 ],
					"source" : [ "phase-print-cycle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-value-a-msg", 0 ],
					"source" : [ "phase-print-value-a-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-value-b-msg", 0 ],
					"source" : [ "phase-print-value-b-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-waveform-msg", 0 ],
					"source" : [ "phase-print-waveform", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-waveform-msg", 0 ],
					"source" : [ "phase-print-waveform-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-rate-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-sync-msg", 0 ],
					"source" : [ "phase-sync-menu", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-sync-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-target-menu", 0 ],
					"source" : [ "phase-target-dual-options", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-target-msg", 0 ],
					"source" : [ "phase-target-menu", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-target-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "phase-target-menu", 0 ],
					"source" : [ "phase-target-normal-options", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-target-speed-on-normal", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-value-a-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-value-b-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "phase-waveform-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "play", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "play-live-trigger", 0 ],
					"source" : [ "play-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "play", 0 ],
					"source" : [ "play-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "prev-bar-trigger", 0 ],
					"source" : [ "prev-bar", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "prev-bar-live-trigger", 0 ],
					"source" : [ "prev-bar-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "prev-bar", 0 ],
					"source" : [ "prev-bar-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "prev-bar-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "prev-bar-msg", 0 ],
					"source" : [ "prev-bar-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "rec-start", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "rec-start-live-trigger", 0 ],
					"source" : [ "rec-start-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "rec-start", 0 ],
					"source" : [ "rec-start-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "redo", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "redo-live-trigger", 0 ],
					"source" : [ "redo-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "redo", 0 ],
					"source" : [ "redo-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "resample", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "resample-live-trigger", 0 ],
					"source" : [ "resample-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "resample", 0 ],
					"source" : [ "resample-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "reverse-msg", 0 ],
					"source" : [ "reverse-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "reverse-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "reverse-region", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "reverse-region-live-trigger", 0 ],
					"source" : [ "reverse-region-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "reverse-region", 0 ],
					"source" : [ "reverse-region-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "reverse-msg", 0 ],
					"source" : [ "reverse-toggle", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "clipboard-view", 1 ],
					"source" : [ "route", 3 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "loop-view", 1 ],
					"source" : [ "route", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "take-view", 1 ],
					"source" : [ "route", 5 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "transport-view", 1 ],
					"source" : [ "route", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "undo-view", 1 ],
					"source" : [ "route", 2 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "save-dialog", 0 ],
					"source" : [ "save-button", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "save-prepend", 0 ],
					"source" : [ "save-dialog", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "save-live-trigger", 0 ],
					"source" : [ "save-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "save-dialog", 0 ],
					"source" : [ "save-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "save-prepend", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "snapshot-msg", 0 ],
					"source" : [ "snapshot-auto", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "snapshot-auto", 0 ],
					"source" : [ "snapshot-auto-load", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "snapshot-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "speed-dial", 0 ],
					"source" : [ "speed-default", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "speed-scale", 0 ],
					"source" : [ "speed-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "speed-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "speed-msg", 0 ],
					"source" : [ "speed-scale", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "split", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-grid-trigger", 0 ],
					"source" : [ "split-grid-beat", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-grid-beat-live-trigger", 0 ],
					"source" : [ "split-grid-beat-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-grid-beat", 0 ],
					"source" : [ "split-grid-beat-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "split-grid-prepend", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-grid-prepend", 0 ],
					"source" : [ "split-grid-store", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-grid-store", 0 ],
					"source" : [ "split-grid-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split-live-trigger", 0 ],
					"source" : [ "split-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "split", 0 ],
					"source" : [ "split-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "stop", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "stop-live-trigger", 0 ],
					"source" : [ "stop-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "stop", 0 ],
					"source" : [ "stop-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "timeline", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline-key-pack", 2 ],
					"source" : [ "timeline-key", 3 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline-key-pack", 1 ],
					"source" : [ "timeline-key", 2 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline-key-pack", 0 ],
					"source" : [ "timeline-key", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline", 0 ],
					"source" : [ "timeline-key-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline-key-msg", 0 ],
					"source" : [ "timeline-key-pack", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline-keyup-msg", 0 ],
					"source" : [ "timeline-keyup", 1 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "timeline", 0 ],
					"source" : [ "timeline-keyup-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track1-level-msg", 0 ],
					"source" : [ "track1-level-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track1-level-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track1-mute-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track1-mute-msg", 0 ],
					"source" : [ "track1-mute-toggle", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track1-mute-msg", 0 ],
					"source" : [ "track1-mute-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track1-pan-msg", 0 ],
					"source" : [ "track1-pan-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track1-pan-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track1-solo-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track1-solo-msg", 0 ],
					"source" : [ "track1-solo-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track2-level-msg", 0 ],
					"source" : [ "track2-level-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track2-level-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track2-mute-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track2-mute-msg", 0 ],
					"source" : [ "track2-mute-toggle", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track2-mute-msg", 0 ],
					"source" : [ "track2-mute-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track2-pan-msg", 0 ],
					"source" : [ "track2-pan-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track2-pan-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track2-solo-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track2-solo-msg", 0 ],
					"source" : [ "track2-solo-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track3-level-msg", 0 ],
					"source" : [ "track3-level-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track3-level-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track3-mute-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track3-mute-msg", 0 ],
					"source" : [ "track3-mute-toggle", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track3-mute-msg", 0 ],
					"source" : [ "track3-mute-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track3-pan-msg", 0 ],
					"source" : [ "track3-pan-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track3-pan-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track3-solo-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track3-solo-msg", 0 ],
					"source" : [ "track3-solo-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track4-level-msg", 0 ],
					"source" : [ "track4-level-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track4-level-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track4-mute-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track4-mute-msg", 0 ],
					"source" : [ "track4-mute-toggle", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track4-mute-msg", 0 ],
					"source" : [ "track4-mute-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track4-pan-msg", 0 ],
					"source" : [ "track4-pan-dial", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track4-pan-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "track4-solo-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "track4-solo-msg", 0 ],
					"source" : [ "track4-solo-toggle-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "undo", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "undo-live-trigger", 0 ],
					"source" : [ "undo-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "undo", 0 ],
					"source" : [ "undo-live-trigger", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "analog-color-msg", 0 ],
					"source" : [ "analog-color-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "analog-color-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "analog-transport-msg", 0 ],
					"source" : [ "analog-transport-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "analog-transport-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "analog-wow-flutter-msg", 0 ],
					"source" : [ "analog-wow-flutter-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "analog-wow-flutter-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "analog-generation-msg", 0 ],
					"source" : [ "analog-generation-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "analog-generation-msg", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "analog-noise-wear-msg", 0 ],
					"source" : [ "analog-noise-wear-live", 0 ]
				}

			}
, 			{
				"patchline" : 				{
					"destination" : [ "engine", 0 ],
					"source" : [ "analog-noise-wear-msg", 0 ]
				}

			}
 ],
		"originid" : "pat-6",
		"parameters" : 		{
			"bounce-live" : [ "bounce-live", "bounce", 0 ],
			"drop-live" : [ "drop-live", "drop", 0 ],
			"dual-a-play-live" : [ "dual-a-play-live", "A play", 0 ],
			"dual-a-rev-live" : [ "dual-a-rev-live", "A rev", 0 ],
			"dual-a-speed-dial" : [ "dual A speed offset", "A spd", 0 ],
			"dual-a-stop-live" : [ "dual-a-stop-live", "stop", 0 ],
			"dual-b-play-live" : [ "dual-b-play-live", "B play", 0 ],
			"dual-b-rev-live" : [ "dual-b-rev-live", "B rev", 0 ],
			"dual-b-speed-dial" : [ "dual B speed offset", "B spd", 0 ],
			"dual-b-stop-live" : [ "dual-b-stop-live", "B stop", 0 ],
			"dual-drift-a-ms-dial" : [ "dual A drift offset ms", "A drift", 0 ],
			"dual-drift-b-ms-dial" : [ "dual B drift offset ms", "B drift", 0 ],
			"dual-enable-live" : [ "dual-enable-live", "dual", 0 ],
			"dual-resync-a-to-b-live" : [ "dual-resync-a-to-b-live", "dual-resync-a-to-b-live", 0 ],
			"dual-resync-b-to-a-live" : [ "dual-resync-b-to-a-live", "dual-resync-b-to-a-live", 0 ],
			"grid-bars-live" : [ "grid-bars-live", "bar", 0 ],
			"grid-bpm-live" : [ "grid-bpm-live", "bpm", 0 ],
			"grid-division-dial" : [ "grid division", "division", 0 ],
			"grid-division-live" : [ "grid-division-live", "div", 0 ],
			"grid-division-step-live" : [ "grid-division-step-live", "div", 0 ],
			"import-live" : [ "import-live", "import", 0 ],
			"join-live" : [ "join-live", "join", 0 ],
			"lift-live" : [ "lift-live", "lift", 0 ],
			"load-live" : [ "load-live", "load", 0 ],
			"merge-drop-live" : [ "merge-drop-live", "merge", 0 ],
			"mute-record-live" : [ "mute-record-live", "mute rec", 0 ],
			"next-bar-live" : [ "next-bar-live", ">", 0 ],
			"normalize-region-live" : [ "normalize-region-live", "norm", 0 ],
			"analog-color-live" : [ "analog-color-live", "color", 0 ],
			"analog-transport-live" : [ "analog-transport-live", "phys", 0 ],
			"analog-wow-flutter-live" : [ "analog-wow-flutter-live", "wow", 0 ],
			"analog-generation-live" : [ "analog-generation-live", "gen", 0 ],
			"analog-noise-wear-live" : [ "analog-noise-wear-live", "wear", 0 ],
			"phase-enable-live" : [ "phase-enable-live", "phase", 0 ],
			"phase-print-cycle-live" : [ "phase-print-cycle-live", "rate", 0 ],
			"phase-print-value-a-live" : [ "phase-print-value-a-live", "min", 0 ],
			"phase-print-value-b-live" : [ "phase-print-value-b-live", "max", 0 ],
			"play-live" : [ "play-live", "play", 0 ],
			"prev-bar-live" : [ "prev-bar-live", "<", 0 ],
			"rec-start-live" : [ "rec-start-live", "record", 0 ],
			"redo-live" : [ "redo-live", "redo", 0 ],
			"resample-live" : [ "resample-live", "resamp", 0 ],
			"reverse-live" : [ "reverse-live", "reverse", 0 ],
			"reverse-region-live" : [ "reverse-region-live", "rev reg", 0 ],
			"save-live" : [ "save-live", "save", 0 ],
			"speed-dial" : [ "speed offset", "speed", 0 ],
			"split-grid-beat-live" : [ "split-grid-beat-live", "grid cut", 0 ],
			"split-live" : [ "split-live", "split", 0 ],
			"stop-live" : [ "stop-live", "stop", 0 ],
			"track1-level-dial" : [ "t1 level", "level", 0 ],
			"track1-mute-toggle-live" : [ "track1-mute-toggle-live", "M", 0 ],
			"track1-pan-dial" : [ "t1 pan", "pan", 0 ],
			"track1-solo-toggle-live" : [ "track1-solo-toggle-live", "S", 0 ],
			"track2-level-dial" : [ "t2 level", "level", 0 ],
			"track2-mute-toggle-live" : [ "track2-mute-toggle-live", "M", 0 ],
			"track2-pan-dial" : [ "t2 pan", "pan", 0 ],
			"track2-solo-toggle-live" : [ "track2-solo-toggle-live", "S", 0 ],
			"track3-level-dial" : [ "t3 level", "level", 0 ],
			"track3-mute-toggle-live" : [ "track3-mute-toggle-live", "M", 0 ],
			"track3-pan-dial" : [ "t3 pan", "pan", 0 ],
			"track3-solo-toggle-live" : [ "track3-solo-toggle-live", "S", 0 ],
			"track4-level-dial" : [ "t4 level", "level", 0 ],
			"track4-mute-toggle-live" : [ "track4-mute-toggle-live", "M", 0 ],
			"track4-pan-dial" : [ "t4 pan", "pan", 0 ],
			"track4-solo-toggle-live" : [ "track4-solo-toggle-live", "S", 0 ],
			"undo-live" : [ "undo-live", "undo", 0 ],
			"parameterbanks" : 			{
				"0" : 				{
					"index" : 0,
					"name" : "",
					"parameters" : [ "-", "-", "-", "-", "-", "-", "-", "-" ]
				}

			}
,
			"inherited_shortname" : 1
		}
,
		"dependency_cache" : [ 			{
				"name" : "useless.taper~.mxo",
				"type" : "iLaX"
			}
, 			{
				"name" : "useless_taper_grid_division.js",
				"bootpath" : "~/Desktop/useless-taper/max/patchers",
				"patcherrelativepath" : ".",
				"type" : "TEXT",
				"implicit" : 1
			}
, 			{
				"name" : "useless_taper_timeline.js",
				"bootpath" : "~/Desktop/useless-taper/max/patchers",
				"patcherrelativepath" : ".",
				"type" : "TEXT",
				"implicit" : 1
			}
 ],
		"autosave" : 0
	}

}
