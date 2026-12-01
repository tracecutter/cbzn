/* options.c - parse command-line options and print help */

/*
DESCRIPTION [[guide.application]]
The launcher selects a named build target and forwards the remaining arguments.
The game processes those arguments before starting the presentation backend.
The executable's --help output owns the option list and control bindings.

The default game uses arcade encounter progression. Supplying --tanks,
--missiles, --landers, or --coptersonly selects custom population rules.
Use --original after those options to return to arcade progression. In
free-drive mode (-p or --play), enemies still move and fire. Their attacks
cannot cost the player a tank, and the player's own controls and firing
remain available.
*/

#include "private/cbzn.h"
#include <getopt.h>
#include <limits.h>
#include <sys/ioctl.h>

/*
 -- Todd W Mummert, December 1990, CMU
*/

enum
    {
    OPTION_ORIGINAL = UCHAR_MAX + 1,
    OPTION_BLOCKS,
    OPTION_TANKS,
    OPTION_MISSILES,
    OPTION_LANDERS,
    OPTION_SALVOS,
    OPTION_COPTERS,
    OPTION_DELAY,
    OPTION_SCORES,
    OPTION_BENCHMARK
    };

struct cliOption
    {
    const char *pName;
    int id;
    const char *pArgument;
    const char *pDescription;
    };

LOCAL const struct cliOption cliOptions[] = {
        {"original", OPTION_ORIGINAL, NULL, "Use Atari-style encounter progression (default)"},
        {"play", 'p', NULL, "Free-drive: enemies attack but cannot kill you"},
        {"benchmark", OPTION_BENCHMARK, "N", "Report frame timing after 1 to 10000 frames (implies --play)"},
        {"blocks", OPTION_BLOCKS, "N", "Number of battlefield obstacles (default 8)"},
        {"tanks", OPTION_TANKS, "N", "Maximum tanks; selects the custom scheduler"},
        {"missiles", OPTION_MISSILES, "N", "Maximum missiles; selects the custom scheduler"},
        {"landers", OPTION_LANDERS, "N", "Maximum landers; selects the custom scheduler"},
        {"salvos", OPTION_SALVOS, "N", "Player salvo slots (default: enemy maximum)"},
        {"coptersonly", OPTION_COPTERS, NULL, "Helicopter practice; selects the custom scheduler"},
        {"delay", OPTION_DELAY, "N", "Simulation delay from 0 to 10 (default 5)"},
        {"quiet", 'q', NULL, "Disable game audio"},
        {"scores", OPTION_SCORES, NULL, "Print the high-score table"},
        {"version", 'V', NULL, "Print the historical CBZone version"},
        {"help", 'h', NULL, "Print this help and exit"}
    };

/*******************************************************************************
*
* optionIntParse - parse a bounded integer option argument
*
* RETURNS: The parsed integer. An invalid argument terminates the program.
*/

LOCAL int optionIntParse
    (
    const char *pText,         /* option argument text */
    int minimum,               /* smallest accepted value */
    int maximum                /* largest accepted value */
    )
    {
    char *pEnd;
    long value;

    errno = 0;
    value = strtol(pText, &pEnd, 10);
    if (errno == ERANGE || pEnd == pText || *pEnd ||
        value < minimum || value > maximum)
        {
        fprintf(stderr, "Invalid integer argument '%s' (expected %d to %d).\n",
                pText, minimum, maximum);
        exit(2);
        }
    return (int)value;
    }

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
#elif defined(CBZONE_SDL)
    helpOptionPrint("R/F", "Left tread forward/reverse (hold the key)");
    helpOptionPrint("O/K", "Right tread forward/reverse (hold the key)");
    helpOptionPrint("Esc", "Quit");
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
#if defined(CBZONE_TERMINAL) || defined(CBZONE_MACOS) || defined(CBZONE_SDL)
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
#if defined(CBZONE_SDL) && defined(CBZONE_ANAGLYPH)
    helpParagraphPrint("Backend: Ubuntu SDL3 red/cyan anaglyph");
#elif defined(CBZONE_SDL) && defined(CBZONE_STEREO)
    helpParagraphPrint("Backend: Ubuntu SDL3 side-by-side stereo");
#elif defined(CBZONE_ANAGLYPH)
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
#elif defined(CBZONE_SDL)
    helpParagraphPrint("Backend: Ubuntu SDL3 mono window");
#elif defined(CBZONE_TERMINAL)
    helpParagraphPrint(
                       "Backend: interactive UTF-8 terminal using Unicode Braille "
                       "graphics");
    helpParagraphPrint(
                       "A terminal size of 120 by 42 cells or larger is recommended.");
#else
    helpParagraphPrint("Backend: test framebuffer");
#endif

    printf("Options:\n");
    for (size_t i = 0; i < NELEMENTS(cliOptions); ++i)
        {
        const struct cliOption *pOption = &cliOptions[i];
        const char *pSpace = pOption->pArgument ? " " : "";
        const char *pArgument = pOption->pArgument ? pOption->pArgument : "";
        char label[40];

        if (pOption->id <= UCHAR_MAX)
            snprintf(label, sizeof(label), "-%c, --%s%s%s",
                     pOption->id, pOption->pName, pSpace, pArgument);
        else
            snprintf(label, sizeof(label), "--%s%s%s",
                     pOption->pName, pSpace, pArgument);
        helpOptionPrint(label, pOption->pDescription);
        }
    putchar('\n');

    helpControlsPrint();

    }

/*******************************************************************************
*
* optionsParse - parse command-line options before initializing the game
*
* Informational commands exit before display or audio startup. Populate the
* derived object counts and offsets after processing the options in order.
*/

void optionsParse
    (
    int argc,                  /* number of command-line arguments */
    char *argv[]               /* command-line argument vector */
    )
    {
    struct option longOptions[NELEMENTS(cliOptions) + 1] = {{0}};
    char shortOptions[2 * NELEMENTS(cliOptions) + 2] = "+";
    size_t nShortOptions = 1;
    const char *pProgram = argv[0];
    Bool showHelp = FALSE;
    Bool showVersion = FALSE;
    Bool showScores = FALSE;
    int id;
    int64_t nObjects;

    *pOptions = (struct options){
        .delay = DELAY,
        .mblocks = MBLOCKS,
        .mlanders = MLANDERS,
        .mtanks = MTANKS,
        .mmissiles = MMISSILES,
        .msalvos = MSALVOS,
        .original = TRUE,
        .loud = TRUE
        };

    for (size_t i = 0; i < NELEMENTS(cliOptions); ++i)
        {
        const struct cliOption *pOption = &cliOptions[i];
        longOptions[i] = (struct option){
            pOption->pName, pOption->pArgument ? required_argument : no_argument,
            NULL, pOption->id
            };
        if (pOption->id <= UCHAR_MAX)
            {
            shortOptions[nShortOptions++] = (char)pOption->id;
            if (pOption->pArgument)
                shortOptions[nShortOptions++] = ':';
            }
        }
    shortOptions[nShortOptions] = '\0';

    while ((id = getopt_long(argc, argv, shortOptions, longOptions, NULL)) != -1)
        {
        switch (id)
        {
        case OPTION_BENCHMARK:
            pOptions->benchmarkFrames = optionIntParse(optarg, 1, 10000);
            pOptions->play = TRUE;
            break;
        case OPTION_DELAY:
            pOptions->delay = optionIntParse(optarg, 0, 10);
            break;
        case OPTION_BLOCKS:
            pOptions->mblocks = optionIntParse(optarg, 0, INT_MAX);
            break;
        case OPTION_LANDERS:
            pOptions->mlanders = optionIntParse(optarg, 0, INT_MAX);
            pOptions->original = FALSE;
            break;
        case OPTION_TANKS:
            pOptions->mtanks = optionIntParse(optarg, 0, INT_MAX);
            pOptions->original = FALSE;
            break;
        case OPTION_MISSILES:
            pOptions->mmissiles = optionIntParse(optarg, 0, INT_MAX);
            pOptions->original = FALSE;
            break;
        case OPTION_SALVOS:
            pOptions->msalvos = optionIntParse(optarg, -1, INT_MAX);
            break;
        case OPTION_COPTERS:
            pOptions->copters = TRUE;
            pOptions->original = FALSE;
            break;
        case OPTION_ORIGINAL:
            pOptions->original = TRUE;
            break;
        case OPTION_SCORES:
            showScores = TRUE;
            break;
        case 'p':
            pOptions->play = TRUE;
            break;
        case 'q':
            pOptions->loud = FALSE;
            break;
        case 'V':
            showVersion = TRUE;
            break;
        case 'h':
            showHelp = TRUE;
            break;
        default:
            fprintf(stderr, "Use --help for available options.\n");
            exit(2);
        }
        }

    if (optind < argc)
        {
        fprintf(stderr, "Unexpected argument '%s'. Use --help for available options.\n",
                argv[optind]);
        exit(2);
        }
    if (showHelp)
        {
        helpPrint(pProgram);
        exit(0);
        }
    if (showVersion)
        {
        printf("Version \"%s\"\n", VERSION);
        exit(0);
        }
    if (showScores)
        {
        pOptions->output = TRUE;
        exit((int)scoresProcess(-1));
        }

    if (pOptions->original)
        {
        pOptions->copters = FALSE;
        pOptions->mlanders = 1;
        pOptions->mmissiles = 1;
        pOptions->mtanks = 1;
        }

    pOptions->menemies =
        (pOptions->mtanks > pOptions->mmissiles ? pOptions->mtanks : pOptions->mmissiles);
    if (!pOptions->menemies)
        {
        fprintf(stderr, "Must have at least one missile or tank.\n");
        exit(2);
        }

    if (pOptions->msalvos == -1)
        pOptions->msalvos = pOptions->menemies;
    nObjects = (int64_t)pOptions->mblocks + pOptions->mlanders +
               2LL * pOptions->menemies + pOptions->msalvos + 1;
    if (nObjects > INT_MAX || (uint64_t)nObjects > SIZE_MAX / sizeof(struct obj))
        {
        fprintf(stderr, "Too many battlefield objects.\n");
        exit(2);
        }
    pOptions->mobjects = (int)nObjects;
    pOptions->estart = 1;
    pOptions->lstart = pOptions->estart + pOptions->menemies;
    pOptions->sstart = pOptions->lstart + pOptions->mlanders;
    pOptions->bstart = pOptions->sstart + pOptions->menemies + pOptions->msalvos;

    if (pOptions->original ||
        (pOptions->mmissiles == MMISSILES && pOptions->mtanks == MTANKS &&
         pOptions->mlanders == MLANDERS && pOptions->mblocks == MBLOCKS &&
         pOptions->delay <= DELAY && pOptions->msalvos == pOptions->menemies))
        pOptions->practice = FALSE;
    else
        pOptions->practice = TRUE;
    if (pOptions->play)
        pOptions->practice = TRUE;
    }
