#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xmltools.h"
#include "rawtui.h"
#include "settings.h"

static char *keyNames[] = {
	"goup",
	"godown",
	"goupl",
	"godownl",
	"gofwd",
	"editname",
	"delete",
	"goback",
	"savedir",
	"loaddir",
	"quit",
	"copy",
	"cut",
	"paste",
	"search",
	"cancelsearch",
	"createfile",
	"createdir",
	"sortingmethod",
	"showsize",
	"shortsize",
	"searchtype",
	"dialog",
	"regfilecolor",
	"execcolor",
	"dircolor",
	"symlinkcolor",
	"danglingsymlinkcolor"
};

#define option_t uint8_t

static xml *config = NULL;

// Gets the value for setting with a specified id
// TODO replace getXMLString id with findElement from xmltools
#define getXMLString(id) (findElement(config, keyNames[id])->args[0].value)

uint8_t offset = 0, currLine = 0, currentrytype = 0, selected = 0;

// Returns the minimum required string length to store a *num* in it
unsigned char getShortLen(uint8_t num)
{
	unsigned short multiplier = 10, len = 1;
	while (num/multiplier)
	{
		++len;
		multiplier*=10;
	}
	return len;
}

// Functions like strcat, but the result is stored in a malloc'd return value, not *string1*
char *strccat(char *string1, const char *string2)
{
	char *result = malloc(strlen(string1)+strlen(string2)+1);
	int x, i;
	for (x = 0; string1[x]; ++x)
		result[x] = string1[x];

	for (i = 0; string2[i]; ++i)
		result[i+x] = string2[i];

	result[i+x] = 0;
	return result;
}

// Converts *keybind* to string and puts it in *dest*
void option_tToStr(option_t keybind, char *dest)
{
	unsigned short multiplier = 1, len = getShortLen(keybind)-1;
	if (!len) dest[0] = '0';
	dest[len+1] = 0;
	while (keybind/multiplier)
	{
		dest[len--] = keybind/multiplier%10+48;
		multiplier*=10;
	}
}

// Gets a name for key *keycode*
char *getKeyName(uint8_t keycode)
{
	char *ret = malloc(4);
	switch (keycode)
	{
		case 32 ... 126: 
		{ ret[0] = keycode; ret[1] = 0; break; }
		case 127:
		{ strcpy(ret, "B-S"); break; }
		case 1 ... 26:
		{ strcpy(ret, "C-"); ret[2] = keycode+96; ret[3] = 0; break; }
		case 27:
		{ strcpy(ret, "Esc"); break; }
		case 170 ... 181:
		{ ret[0] = 'F'; option_tToStr(keycode-169, &ret[1]); break; } // f's
		case 182:
		{ strcpy(ret, "Ins"); break; }
		case 183:
		{ strcpy(ret, "Del"); break; }
		case 185:
		{ strcpy(ret, "End"); break; }
		case 186:
		{ strcpy(ret, "PgU"); break; }
		case 187:
		{ strcpy(ret, "PgD"); break; }
		case 188:
		{ strcpy(ret, "Up"); break; }
		case 189:
		{ strcpy(ret, "Dn"); break; }
		case 190:
		{ strcpy(ret, "ARr"); break; }
		case 191:
		{ strcpy(ret, "ARl"); break; }
		default:
		{ strcpy(ret, "?-?"); break; }
	}
	return ret;
}

// Converts *string* to option_t and return it as return value
option_t strTooption_t(char *string)
{
	option_t keybind = 0;
	for (int i = 0; string[i]; ++i)
	{
		keybind*=10;
		keybind+=string[i]-48;
	}
	return keybind;
}

// Rewrites the current string *setting* with color pair 4 enabled at line *offset*
void bindSetting(uint8_t line, char *setting)
{
	wrcolorpair(7);
	moveprint(line-offset, 0, setting);
	wrcolorpair(0);
}

// Rewrites the current string *setting* with REVERSE attribute enabled at line *offset*
void highlightSetting(uint8_t line, char *setting)
{
	wrattr(REVERSE);
	move(line-offset, 0);
	print(setting);
	wrattr(NORMAL);

	if (line<18)
	{
		print(" : ");
		char *keyname = getKeyName(strTooption_t(getXMLString(line)));
		print(keyname);
		free(keyname);
	}
}

// Draws color example with attribute NORMAL and colorpair specified
void drawColorOption(uint8_t line, char *entrytype, uint8_t colorpair)
{
	wrattr(NORMAL);
	wrcolorpair(colorpair);
	moveprint(line-offset, 0, entrytype);
	wrattr(NORMAL);
}

// Draws color example with attribute REVERSE and colorpair specified
void highlightColorOption(uint8_t line, char *entrytype, uint8_t colorpair)
{
	wrattr(REVERSE);
	wrcolorpair(colorpair);
	moveprint(line-offset, 0, entrytype);
	wrcolorpair(0);
	wrattr(NORMAL);
}

// clears the specified by *line* line
void clearSettingLine(int line)
{
	move(line-offset, 0);
	clearline();
}

// Rewrites the current string *setting* with NORMAL attribute enabled at line *offset*
void dehighlightSetting(int line, char *setting)
{
	moveprint(line-offset, 0, setting);
}

// Updates color pair specified
void updatecolorpair(uint8_t colorpairid)
{
	char *str = getXMLString(22+colorpairid);
	initcolorpair(colorpairid, str[0]-48, str[1]-48);
}

// Checks if a keybind is already in use
int findkeybind(uint8_t keybind, uint8_t id)
{
	char keybind_s[3];
	option_tToStr(keybind, (char*)keybind_s);
	if (keybind>='1'&&keybind<='4') return 1;
	for (int i = 0; i<16; ++i)
	{
		if (i==id) continue;
		if (!strcmp(keybind_s, getXMLString(i))) return 1;
	}
	return 0;
}

xml *getDefaultConfig(uint8_t defconfigId)
{
	option_t defaultConfigs[2][OPTIONSCOUNT] = {
		{ // default
			188,
			189,
			186,
			187,
			190,
			171,
			183,
			191,
			19,
			12,
			113,
			3,
			24,
			22,
			47,
			63,
			102,
			100,
			0,
			1,
			1,
			1,
			1,
			70,
			20,
			40,
			60,
			10
		},
		{ // vim
			107,
			106,
			75,
			74,
			108,
			114,
			68,
			104,
			89,
			80,
			113,
			121,
			100,
			112,
			47,
			63,
			110,
			78,
			0,
			1,
			1,
			1,
			1,
			70,
			20,
			40,
			60,
			10
		}
	};

	xml *doc = initEmptyXML();
	xmlTag tag;
	char buf[4];

	for (uint8_t i = 0; i<OPTIONSCOUNT; ++i)
	{
		tag.tagName = malloc(strlen(keyNames[i])+1);
		strcpy(tag.tagName, keyNames[i]);
		tag.child = 0;
		tag.isString = 0;
		tag.args = malloc(sizeof(xmlArg));
		tag.args[0].name = malloc(6);
		strcpy(tag.args[0].name, "value");
		option_tToStr(defaultConfigs[defconfigId][i], buf);
		tag.args[0].value = malloc(strlen(buf)+1);
		strcpy(tag.args[0].value, buf);
		tag.argsQty = 1;
		appendElement(doc, tag);
	}

	return doc;
}

// Writes config *config* at *configFile*
void saveConfig()
{
	FILE *configFile;
	char *configPath = strccat(getenv("HOME"), "/.config/fterman.conf");
	configFile = fopen(configPath, "w");
	if (!configFile)
	{
		fprintf(stderr, "Could not write config file to %s\n", configPath);
		free(configPath);
		return;
	}
	free(configPath);
	char *configString = xmlToString(config, 1);
	fputs(configString, configFile);
	fclose(configFile);
	free(configString);
}


// Loads config from *configFile* and returns it as return value
struct config_s loadConfig(uint8_t forceRegen)
{
	if (forceRegen) goto defaultconfig;
	if (config) goto parseconfig;
	struct config_s configstruct;
	char *configPath = strccat(getenv("HOME"), "/.config/fterman.conf");
	FILE *configFile = fopen(configPath, "r");
	free(configPath);

	char *confstring;
	int size;

	if (!configFile)
	{
defaultconfig:
		puts("Select the config layout:\n1:\tDefault (similar to layouts in GUI file managers)\n2:\tInspired by VI\n3:\tOpen settings");
		char res = getchar();
		if (res=='2')
			config = getDefaultConfig(1);
		else
			config = getDefaultConfig(0);
		saveConfig();
		if (res=='3')
		{
			init();
			getTermXY(&maxy, &maxx);
			setcursor(0);
			for (int i = 1; i<=5; ++i)
				updatecolorpair(i);
			return openSettings();
		}
		goto parseconfig;
	}


	fseek(configFile, 0, SEEK_END);
	size = ftell(configFile);
	fseek(configFile, 0, SEEK_SET);

	confstring = malloc(size+1);
	fread(confstring, 1, size, configFile);
	confstring[size] = 0;

	fclose(configFile);

	config = parseXML(confstring);
	free(confstring);
	if (!config||config->tagQty!=OPTIONSCOUNT||config->tagArr[0].child) // 0 length file or outdated config
		goto defaultconfig;

parseconfig:
	configstruct.goUp = strTooption_t(getXMLString(0));
	configstruct.goDown = strTooption_t(getXMLString(1));
	configstruct.goUpLong = strTooption_t(getXMLString(2));
	configstruct.goDownLong = strTooption_t(getXMLString(3));
	configstruct.goFwd = strTooption_t(getXMLString(4));
	configstruct.editfile = strTooption_t(getXMLString(5));
	configstruct.deletefile = strTooption_t(getXMLString(6));
	configstruct.goBack = strTooption_t(getXMLString(7));
	configstruct.savedir = strTooption_t(getXMLString(8));
	configstruct.loaddir = strTooption_t(getXMLString(9));
	configstruct.quit = strTooption_t(getXMLString(10));
	configstruct.copy = strTooption_t(getXMLString(11));
	configstruct.cut = strTooption_t(getXMLString(12));
	configstruct.paste = strTooption_t(getXMLString(13));
	configstruct.search = strTooption_t(getXMLString(14));
	configstruct.cancelsearch = strTooption_t(getXMLString(15));
	configstruct.createfile = strTooption_t(getXMLString(16));
	configstruct.createdir = strTooption_t(getXMLString(17));
	configstruct.sortingmethod = getXMLString(18)[0]-48;
	configstruct.showsize = getXMLString(19)[0]-48;
	configstruct.shortsize = getXMLString(20)[0]-48;
	configstruct.searchtype = getXMLString(21)[0]-48;
	configstruct.dialog = getXMLString(22)[0]-48;
	updatecolorpair(1);
	updatecolorpair(2);
	updatecolorpair(3);
	updatecolorpair(4);
	updatecolorpair(5);
	return configstruct;
}

// Frees config structure
void freeConfig()
{
	freeXML(config);
}

static char *settings[] = { "Move up an entry", "Move down an entry", "Move up a page", "Move down a page", "Open file or directory", "Rename file", "Delete file", "Go back a directory", "Save current path", "Load saved path", "Quit", "Copy", "Cut", "Paste", "Search", "Clear search entry", "Create a file", "Create a directory"};
static char *sortingmethods[] = { "< Alphabetic (A-Z) >", "< Alphabetic (Z-A) >", "< Size (low to high) >", "< Size (high to low) >", "< Last accessed (old to new) >", "< Last accessed (new to old) >", "< Last modified (old to new) >", "< Last modified (new to old) >" };
static char *sizestatetext[] = { "Hide size", "Show size" };
static char *sizelengthtext[] = { "Long size", "Short size" };
static char *searchtext[] = { "Use static search", "Use dynamic search" };
static char *dialogtext[] = { "Hide confirmation dialog", "Show confirmation dialog" };
static char *entrytypes[] = { "< Regular file >", "< Executable >", "< Directory >", "< Symlink >", "< Dangling symlink >" };
static char *colortext[] = { "< Foreground color >", "< Background color >" };

// Used to (re)draw the settings on opening or after a resize
void drawSettings()
{
	wrcolorpair(0);
	if (currLine-offset>=maxy)
		offset = currLine;

	clear();

	for (int i = offset; i<26&&(i-offset<=maxy); ++i)
	{
		if (i==currLine) wrattr(REVERSE);
		if (selected)
		{
			wrattr(NORMAL);
			wrcolorpair(7);
		}
		switch (i)
		{
			case 0 ... 17:
			{
				moveprint(i-offset, 0, settings[i]);
				wrattr(NORMAL);
				print(" : ");
				char *keycode = getKeyName(strTooption_t(getXMLString(i)));
				print(keycode);
				free(keycode);
				break;
			}
			case 18:
			{
				uint8_t index = getXMLString(i)[0]-48;
				moveprint(i-offset, 0, sortingmethods[index]);
				break;
			}
			case 19:
			{
				uint8_t index = getXMLString(i)[0]-48;
				moveprint(i-offset, 0, sizestatetext[index]);
				break;
			}
			case 20:
			{
				uint8_t index = getXMLString(i)[0]-48;
				moveprint(i-offset, 0, sizelengthtext[index]);
				break;
			}
			case 21:
			{
				uint8_t index = getXMLString(i)[0]-48;
				moveprint(i-offset, 0, searchtext[index]);
				break;
			}
			case 22:
			{
				uint8_t index = getXMLString(i)[0]-48;
				moveprint(i-offset, 0, dialogtext[index]);
				break;
			}
			case 23:
			{
				wrcolorpair(currentrytype+1);
				moveprint(i-offset, 0, entrytypes[currentrytype]);
				wrcolorpair(0);
				break;
			}
			case 24:
			{
				moveprint(i-offset, 0, colortext[0]);
				break;
			}
			case 25:
			{
				moveprint(i-offset, 0, colortext[1]);
				break;
			}
		}
		wrattr(NORMAL);
	}
}

// Draws the main settings menu, returns the updated config
struct config_s openSettings()
{
	// TODO use keybinds for settings
	drawSettings();
	uint8_t ch;
	while((ch=inesc())!=strTooption_t(getXMLString(10)))
	{
		switch (ch)
		{
			case 13: //enter
			{
				switch (currLine)
				{
					case 0 ... 17: // keybinds
					{
						selected = 1;
						bindSetting(currLine, settings[currLine]);
						do ch = inesc();
						while (findkeybind(ch, currLine));
						selected = 0;
						char *str = getXMLString(currLine);
						str = realloc(str, getShortLen(ch)+1);
						option_tToStr(ch, str);
						clearSettingLine(currLine);
						highlightSetting(currLine, settings[currLine]);
						break;
					}
					case 19: // show size
					{
						char *str = getXMLString(currLine);
						str[0] = !(str[0]!=48)+48;
						clearSettingLine(currLine);
						highlightSetting(currLine, sizestatetext[str[0]-48]);
						break;
					}
					case 20: // size length
					{
						char *str = getXMLString(currLine);
						str[0] = !(str[0]!=48)+48;
						clearSettingLine(currLine);
						highlightSetting(currLine, sizelengthtext[str[0]-48]);
						break;
					}
					case 21: // search : dynamic/static
					{
						char *str = getXMLString(currLine);
						str[0] = !(str[0]!=48)+48;
						clearSettingLine(currLine);
						highlightSetting(currLine, searchtext[str[0]-48]);
						break;
					}
					case 22:
					{
						char *str = getXMLString(currLine);
						str[0] = !(str[0]!=48)+48;
						clearSettingLine(currLine);
						highlightSetting(currLine, dialogtext[str[0]-48]);
						break;
					}
					default: break;
				}
				break;
			}
			case 190: //right
			{
				switch (currLine)
				{
					case 18: // sorting methods
					{
						char *str = getXMLString(currLine);
						if (str[0]==55) str[0] = 47;
						++str[0];
						clearSettingLine(currLine);
						highlightSetting(currLine, sortingmethods[str[0]-48]);
						break;
					}
					case 23: // entry types for colors
					{
						if (currentrytype==4) currentrytype = -1;
						++currentrytype;
						clearSettingLine(currLine);
						highlightColorOption(currLine, entrytypes[currentrytype], currentrytype+1);
						break;
					}
					case 24: // foreground
					{
						char *str = getXMLString(22+currentrytype);
						str[0] -= 8*(str[0]==55);
						++str[0];
						updatecolorpair(currentrytype+1);
						drawColorOption(currLine-1, entrytypes[currentrytype], currentrytype+1);
						break;
					}
					case 25: // background
					{
						char *str = getXMLString(22+currentrytype);
						str[1] -= 8*(str[1]==55);
						++str[1];
						updatecolorpair(currentrytype+1);
						drawColorOption(currLine-2, entrytypes[currentrytype], currentrytype+1);
						break;
					}
				}
				break;
			}
			case 191: //left
			{
				switch (currLine)
				{
					case 18: // sorting method
					{
						char *str = getXMLString(currLine);
						if (str[0]==48) str[0] = 56;
						--str[0];
						clearSettingLine(currLine);
						highlightSetting(currLine, sortingmethods[str[0]-48]);
						break;
					}
					case 23: // color preview
					{
						if (currentrytype==0) currentrytype = 5;
						--currentrytype;
						clearSettingLine(currLine);
						highlightColorOption(currLine, entrytypes[currentrytype], currentrytype+1);
						break;
					}
					case 24: // foreground
					{
						char *str = getXMLString(22+currentrytype);
						if (str[0]==48) str[0] = 56;
						--str[0];
						updatecolorpair(currentrytype+1);
						drawColorOption(currLine-1, entrytypes[currentrytype], currentrytype+1);
						break;
					}
					case 25: // background
					{
						char *str = getXMLString(22+currentrytype);
						if (str[1]==48) str[1] = 56;
						--str[1];
						updatecolorpair(currentrytype+1);
						drawColorOption(currLine-2, entrytypes[currentrytype], currentrytype+1);
						break;
					}
					default: break;
				}
				break;
			}
			case 189: //down
			{	
				if (currLine<24)
				{
					switch (currLine)
					{
						case 17: // keybinds => sorting method
						{
							dehighlightSetting(currLine, settings[currLine]);
							++currLine;
							highlightSetting(currLine, sortingmethods[getXMLString(currLine)[0]-48]);
							break;
						}
						case 18: // sorting method => show size
						{
							dehighlightSetting(currLine, sortingmethods[getXMLString(currLine)[0]-48]); 
							++currLine;
							highlightSetting(currLine, sizestatetext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 19: // show size => size length
						{
							dehighlightSetting(currLine, sizestatetext[getXMLString(currLine)[0]-48]);
							++currLine;
							highlightSetting(currLine, sizelengthtext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 20: // size length => search type
						{
							dehighlightSetting(currLine, sizelengthtext[getXMLString(currLine)[0]-48]);
							++currLine;
							highlightSetting(currLine, searchtext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 21: // search type => dialog visibility
						{
							dehighlightSetting(currLine, searchtext[getXMLString(currLine)[0]-48]);
							++currLine;
							highlightSetting(currLine, dialogtext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 22: // dialog visibility => color preview
						{
							dehighlightSetting(currLine, dialogtext[getXMLString(currLine)[0]-48]);
							++currLine;
							highlightColorOption(currLine, entrytypes[currentrytype], currentrytype+1);
							break;
						}
						case 23: // color preview => foreground selector
						{
							drawColorOption(currLine, entrytypes[currentrytype], currentrytype+1);
							++currLine;
							highlightSetting(currLine, colortext[0]);
							break;
						}
						case 24: // foreground selector => background selector
						{
							dehighlightSetting(currLine, colortext[0]);
							++currLine;
							highlightSetting(currLine, colortext[1]);
							break;
						}
						default: // moving between keybinds
						{
							dehighlightSetting(currLine, settings[currLine]); 
							++currLine;
							highlightSetting(currLine, settings[currLine]);
							break;
						}
					}
					if (currLine-offset>=maxy&&currLine<25)
					{
						++offset;
						drawSettings();
					}
				}
				break;
			}
			case 188: //up
			{
				if (currLine>0)
				{
					switch (currLine)
					{
						case 18: // keybinds <= sorting method 
						{
							dehighlightSetting(currLine, sortingmethods[getXMLString(currLine)[0]-48]);
							--currLine;
							highlightSetting(currLine, settings[currLine]);
							break;
						}
						case 19: // sorting method <= show size
						{
							dehighlightSetting(currLine, sizestatetext[getXMLString(currLine)[0]-48]);
							--currLine;
							highlightSetting(currLine, sortingmethods[getXMLString(currLine)[0]-48]); 
							break;
						}
						case 20: // show size <= size length
						{
							dehighlightSetting(currLine, sizelengthtext[getXMLString(currLine)[0]-48]); 
							--currLine;
							highlightSetting(currLine, sizestatetext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 21: // size length <= search type
						{
							dehighlightSetting(currLine, searchtext[getXMLString(currLine)[0]-48]); 
							--currLine;
							highlightSetting(currLine, sizelengthtext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 22: // search type <= dialog visibility
						{
							dehighlightSetting(currLine, dialogtext[getXMLString(currLine)[0]-48]);
							--currLine;
							highlightSetting(currLine, searchtext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 23: // dialog visibility <= color preview
						{
							drawColorOption(currLine, entrytypes[currentrytype], currentrytype+1);
							--currLine;
							highlightSetting(currLine, dialogtext[getXMLString(currLine)[0]-48]);
							break;
						}
						case 24: // color preview <= foreground selector
						{
							dehighlightSetting(currLine, colortext[0]);
							--currLine;
							highlightColorOption(currLine, entrytypes[currentrytype], currentrytype+1);
							break;
						}
						case 25: // foreground selector <= background selector
						{
							dehighlightSetting(currLine, colortext[1]);
							--currLine;
							highlightSetting(currLine, colortext[0]);
							break;
						}
						default: // moving between keybinds
						{
							dehighlightSetting(currLine, settings[currLine]);
							--currLine;
							highlightSetting(currLine, settings[currLine]);
							break;
						}
					}
					if (currLine<offset+1&&currLine>0)
					{
						--offset;
						drawSettings();
					}
				}
				break;
			}
			default: break;
		}
	}
	saveConfig();
	return loadConfig(0);
}
