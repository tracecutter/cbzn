#include "private/cbzn.h"
#include <sys/ioctl.h>
/*
 * cbzone_parseopts.c
 *  -- Todd W Mummert, December 1990, CMU
 *
 * RCS Info
 *  $Header: c_parseopts.c,v 1.1 91/01/12 02:03:36 mummert Locked $
 *
 * Parse the options, read the MOTD, etc...
 *
 * The prints in these routines will never go the game window, as it
 * does not exist.  cbzone cannot be backgrounded from the beginning
 * since the execl will block on tty output.  To allow this we create
 * yet another flag that specifies that motd is not to be read.
 */

/*******************************************************************************
*
* helpFilePage - display a legacy help file through the configured pager
*
* RETURNS: 0 after waiting for the pager, or 1 on a local setup failure.
*/

int helpFilePage
    (
    pFileName                  /* file name relative to the legacy help directory */
    )
char *pFileName;
    {
    char buf[100], *pPager, *getenv();
    static char defaultpager[] = PAGER;
    FILE *pFile;

    if ((pPager = getenv("PAGER")) == NULL)
        pPager = defaultpager;
    sprintf(buf, "%s%s", TANKDIR, pFileName);
    if ((pFile = fopen(buf, "r")) != NULL)
        {
        fclose(pFile);
        switch (fork())
        {
        case 0:
            execl(pPager, pPager, buf, (char *)NULL);
            fprintf(stderr, "Exec of %s failed\n", pPager);
            return 1;
        case -1:
            fprintf(stderr, "Unable to fork process\n");
            return 1;
        default:
            wait(0);
            break;
        }
        }
    else
        {
        fprintf(stderr, "File %s not found or unreadable.\n", buf);
        return 1;
        }
    return 0;
    }

/*******************************************************************************
*
* optionIntParse - parse an integer option argument
*
* RETURNS: The parsed integer. An invalid argument terminates the program.
*/

int optionIntParse
    (
    pText                      /* option argument text */
    )
char *pText;
    {
    char rest[100];
    int num;

    if (sscanf(pText, "%d%s", &num, rest) != 1)
        {
        printf("Error in optional argument %s; use -help for help.\n", pText);
        exit(0);
        }
    return (num);
    }

#define MAXOPTIONS 21
#define OPTIONINT 7
extern const char cbzone_doc_tank_movement[];
extern const char cbzone_doc_firing[];
extern const char cbzone_doc_radar[];
extern const char cbzone_doc_cover[];
extern const char cbzone_doc_scoring[];

static int help_width = 80;

/*******************************************************************************
*
* helpWidthSet - choose a width for wrapped command-line help
*/

LOCAL void helpWidthSet
    (
    void
    )
    {
    const char *columns = getenv("COLUMNS");
    long value = columns ? strtol(columns, NULL, 10) : 0;
    struct winsize size;
    if (isatty(STDOUT_FILENO) && ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
        size.ws_col > 0)
        value = size.ws_col;
    if (value >= 20)
        help_width = value > 100 ? 100 : (int)value;
    }

/*******************************************************************************
*
* helpWrappedTextPrint - print text wrapped to the help width
*/

LOCAL void helpWrappedTextPrint
    (
    const char *first_prefix,  /* prefix for the first line */
    const char *next_prefix,   /* prefix for continuation lines */
    const char *text           /* text to wrap */
    )
    {
    const char *word = text;
    int column = (int)strlen(first_prefix);
    int prefix_column = column;
    int have_word = 0;

    fputs(first_prefix, stdout);
    while (*word)
        {
        const char *end;
        int length;
        while (*word == ' ' || *word == '\t' || *word == '\n')
            word++;
        if (!*word)
            break;
        end = word;
        while (*end && *end != ' ' && *end != '\t' && *end != '\n')
            end++;
        length = (int)(end - word);
        if (have_word && column + 1 + length > help_width)
            {
            putchar('\n');
            fputs(next_prefix, stdout);
            column = (int)strlen(next_prefix);
            prefix_column = column;
            have_word = 0;
            }
        if (have_word)
            {
            putchar(' ');
            column++;
            }
        fwrite(word, 1, (size_t)length, stdout);
        column += length;
        have_word = column > prefix_column;
        word = end;
        }
    putchar('\n');
    }

/*******************************************************************************
*
* helpParagraphPrint - print a wrapped help paragraph
*/

LOCAL void helpParagraphPrint
    (
    const char *text           /* paragraph text */
    )
    {
    helpWrappedTextPrint("", "", text);
    putchar('\n');
    }

/*******************************************************************************
*
* helpOptionPrint - print a command-line option and its description
*/

LOCAL void helpOptionPrint
    (
    const char *name,          /* option label */
    const char *description    /* option description */
    )
    {
    char first[64];
    if (help_width < 48)
        {
        helpWrappedTextPrint("  ", "  ", name);
        helpWrappedTextPrint("    ", "    ", description);
        return;
        }
    snprintf(first, sizeof(first), "  %-18s", name);
    helpWrappedTextPrint(first, "                    ", description);
    }

/*******************************************************************************
*
* helpInstructionPrint - print a labeled cabinet instruction
*/

LOCAL void helpInstructionPrint
    (
    const char *name,          /* instruction label */
    const char *description    /* instruction text */
    )
    {
    helpWrappedTextPrint("  ", "  ", name);
    helpWrappedTextPrint("    ", "    ", description);
    putchar('\n');
    }

/*******************************************************************************
*
* programBasenameGet - locate the executable name within a path
*
* RETURNS: A pointer into the supplied string at its final path component.
*/

LOCAL const char *programBasenameGet
    (
    const char *path           /* path supplied as the executable name */
    )
    {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
    }

/*******************************************************************************
*
* helpControlsPrint - print the control bindings in command-line help
*/

LOCAL void helpControlsPrint
    (
    void
    )
    {
    printf("Controls:\n");
#ifdef CBZONE_TERMINAL
    helpOptionPrint("R/F", "Left tread forward/reverse");
    helpOptionPrint("O/K", "Right tread forward/reverse");
    helpOptionPrint("Arrow keys", "Move the proportional virtual joystick");
    helpOptionPrint("H/J/L",
                    "Move joystick left/down/right (arrow alternatives)");
    helpOptionPrint("Ctrl-L", "Redraw the terminal");
#elif defined(CBZONE_MACOS)
    helpOptionPrint("R/F", "Left tread forward/reverse (hold the key)");
    helpOptionPrint("O/K", "Right tread forward/reverse (hold the key)");
    helpOptionPrint("Arrow keys", "Move the proportional virtual joystick");
    helpOptionPrint("Command-R", "Redraw");
#else
    helpOptionPrint("Mouse movement", "Steer with the on-screen joystick");
    helpOptionPrint("Left button", "Fire");
    helpOptionPrint("Middle button", "Centre controls and stop");
    helpOptionPrint("Right button", "Toggle steering sensitivity");
    helpOptionPrint("P/C", "Pause/continue");
    helpOptionPrint("R", "Redraw");
#endif
#if defined(CBZONE_TERMINAL) || defined(CBZONE_MACOS)
    helpOptionPrint("Space", "Fire");
    helpOptionPrint("X", "Centre controls and stop");
    helpOptionPrint("G", "Toggle steering sensitivity");
    helpOptionPrint("P", "Pause or resume");
#endif
    helpOptionPrint("Q", "Quit");
    putchar('\n');
    }

/*******************************************************************************
*
* helpPrint - print command-line help
*/

LOCAL void helpPrint
    (
    const char *program        /* executable name or path */
    )
    {
    helpWidthSet();
    printf("Usage: %s [options]\n\n", programBasenameGet(program));
#ifdef CBZONE_ANAGLYPH
    helpParagraphPrint("Backend: native macOS red/cyan anaglyph stereo window");
#elif defined(CBZONE_STEREO) && defined(CBZONE_MACOS)
    helpParagraphPrint("Backend: native macOS side-by-side stereo");
    helpParagraphPrint(
                       "With an extended display, the first non-main screen is "
                       "covered with an aspect-correct SBS image suitable for a "
                       "3D TV. With one display, a resizable development window "
                       "is used instead.");
#elif defined(CBZONE_MACOS)
    helpParagraphPrint("Backend: native macOS Cocoa window");
#elif defined(CBZONE_TERMINAL)
    helpParagraphPrint(
                       "Backend: interactive UTF-8 terminal using Unicode Braille "
                       "graphics");
    helpParagraphPrint(
                       "A terminal size of 120 by 42 cells or larger is recommended.");
#else
    helpParagraphPrint("Backend: X11");
#endif

    printf("Gameplay options:\n");
    helpOptionPrint("-original",
                    "Use Atari-style encounter progression (default)");
    helpOptionPrint("-p, --play",
                    "Free-drive: enemies attack but cannot kill you");
    helpOptionPrint("-blocks N", "Number of battlefield obstacles (default 8)");
    helpOptionPrint("-tanks N", "Maximum tanks; selects the custom scheduler");
    helpOptionPrint("-missiles N",
                    "Maximum missiles; selects the custom scheduler");
    helpOptionPrint("-landers N",
                    "Maximum landers; selects the custom scheduler");
    helpOptionPrint("-salvos N", "Player salvo slots (default: enemy maximum)");
    helpOptionPrint("-coptersonly",
                    "Helicopter practice; selects the custom scheduler");
    helpOptionPrint("-delay N", "Simulation delay from 0 to 10 (default 5)");
    putchar('\n');

    printf("General options:\n");
    helpOptionPrint("-quiet", "Disable game audio");
    helpOptionPrint("-version", "Print the historical CBZone version");
    helpOptionPrint("-h, --help", "Print this help and exit");
#if !defined(CBZONE_TERMINAL) && !defined(CBZONE_MACOS)
    helpOptionPrint("-scores", "Print the high-score table");
    helpOptionPrint("-nooutput", "Suppress terminal messages and the MOTD");
    helpOptionPrint("-mono", "Draw white on black");
    helpOptionPrint("-cursor", "Show the X11 cursor");
    helpOptionPrint("-defaultcolormap", "Use the existing X11 colormap");
    helpOptionPrint("-nofullscreen", "Use a game-sized window");
    helpOptionPrint("-xrm RESOURCE", "Set an X resource");
    helpOptionPrint("-help", "Open the complete legacy help file");
#endif
    putchar('\n');

    helpControlsPrint();

    printf("Original cabinet player instructions\n");
    helpInstructionPrint("Tank movement", cbzone_doc_tank_movement);
    helpInstructionPrint("Firing", cbzone_doc_firing);
    helpInstructionPrint("Radar and warnings", cbzone_doc_radar);
    helpInstructionPrint("Cover and obstacles", cbzone_doc_cover);
    helpInstructionPrint("Scoring and bonus tanks", cbzone_doc_scoring);
    }

/*******************************************************************************
*
* optionsParse - apply command-line options and handle informational requests
*
* Legacy parser context:
* the following routine may be called in one of two ways...
*  either w/ the display set or without...if without, then we
*  will need to parse all the options...otherwise the resources should
*  have taken care of most of them for us.
*
*  now even if the display is set, we may get options that were
*  ambiguous.
*
*  since options are more than one letter, we can't use getopt.
*/

void optionsParse
    (
    argc,                      /* number of command-line arguments */
    argv,                      /* command-line argument vector */
    status                     /* whether to apply game configuration after parsing */
    ) int argc;
char *argv[];
Bool status;
    {
    int ixOption;
    Bool early_exit = False;
    Bool modern_help = False;
    const char *program = argv[0];

    static char *optionNames[] = {
        "-xrm",     "-delay",           "-blocks",
        "-landers", "-tanks",           "-missiles",
        "-salvos",  "-coptersonly",     "-quiet",
        "-scores",  "-original",        "-version",
        "-help",    "-nooutput",        "-mono",
        "-cursor",  "-defaultcolormap", "-nofullscreen",
        "-p",       "--play",           "--help"
        };

    for (argc--, argv++; argc > 0; argc--, argv++)
        {
        if (!strcmp(*argv, "-h") || !strcmp(*argv, "--help"))
            {
            modern_help = True;
            continue;
            }
        for (ixOption = 0; ixOption < MAXOPTIONS; ixOption++)
            if (!strncmp(*argv, optionNames[ixOption], strlen(*argv)))
                break;
        if (ixOption < OPTIONINT)
            {
            argc--;
            argv++;
            }
        switch (ixOption)
        {
        case 0:                /* xrm */
            break;
        case 1:                /* delay */
            opt->delay = optionIntParse(*argv);
            break;
        case 2:                /* blocks*/
            opt->mblocks = optionIntParse(*argv);
            break;
        case 3:                /* landers */
            opt->mlanders = optionIntParse(*argv);
            opt->original = False;
            break;
        case 4:                /* tanks */
            opt->mtanks = optionIntParse(*argv);
            opt->original = False;
            break;
        case 5:                /* missiles */
            opt->mmissiles = optionIntParse(*argv);
            opt->original = False;
            break;
        case 6:                /* salvos */
            opt->msalvos = optionIntParse(*argv);
            break;
        case 7:                /* copter practice */
            opt->copters = True;
            opt->original = False;
            break;
        case 8:                /* quiet mode */
            opt->loud = False;
            break;
        case 9:                /* scores only */
            opt->scores = True;
            break;
        case 10:               /* original */
            opt->original = True;
            break;
        case 11:               /* version */
            opt->version = True;
            break;
        case 12:               /* help */
            opt->help = True;
            break;
        case 13:               /* nooutput */
            opt->output = False;
            break;
        case 14:               /* monocolor */
            opt->mono = True;
            break;
        case 15:               /* cursor */
            opt->cursor = True;
            break;
        case 16:               /* default colormap */
            opt->defaultcolormap = True;
            break;
        case 17:               /* fullscreen */
            opt->fullscreen = False;
            break;
        case 18:               /* short free-drive mode */
        case 19:               /* long free-drive mode */
            opt->play = True;
            opt->practice = True;
            break;
        case 20:               /* modern stdout help */
            modern_help = True;
            break;
        }
        }

    if (opt->scores || opt->help || opt->version || modern_help)
        early_exit = True;

    if (opt->output)
        {
        helpFilePage("cbzone.motd");

        if (opt->scores)
            scoresProcess(-1);

        if (opt->help && helpFilePage("cbzone.help"))
            printf("Sorry help information not available.\n");
        }

    if (opt->version)
        printf("\nVersion \"%s\"\n", VERSION);

    if (modern_help)
        helpPrint(program);

    if (early_exit)
        exit(0);

    if (!status)
        return;

    if (opt->original)
        {
        opt->copters = False;
        opt->mlanders = 1;
        opt->mmissiles = 1;
        opt->mtanks = 1;
        }

    opt->menemies =
        (opt->mtanks > opt->mmissiles ? opt->mtanks : opt->mmissiles);
    if (!opt->menemies)
        {
        printf("Must have at least one missile or tank.\n");
        exit(1);
        }

    if (opt->msalvos == -1)
        opt->msalvos = opt->menemies;
    opt->mobjects =
        opt->mblocks + opt->mlanders + 2 * opt->menemies + opt->msalvos + 1;
    opt->estart = 1;
    opt->lstart = opt->estart + opt->menemies;
    opt->sstart = opt->lstart + opt->mlanders;
    opt->bstart = opt->sstart + opt->menemies + opt->msalvos;

    if (opt->original ||
        (opt->mmissiles == MMISSILES && opt->mtanks == MTANKS &&
         opt->mlanders == MLANDERS && opt->mblocks == MBLOCKS &&
         opt->delay <= DELAY && opt->msalvos == opt->menemies))
        opt->practice = False;
    else
        opt->practice = True;
    if (opt->play)
        opt->practice = True;
    }
