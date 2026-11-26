#include "c_includ.h"
#ifndef WIN32
#include <sys/ioctl.h>
#endif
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

int pager(file)
char *file;
    {
    char buf[100], *pager, *getenv();
    static char defaultpager[] = PAGER;
    FILE *f;

    if ((pager = getenv("PAGER")) == NULL)
        pager = defaultpager;
    sprintf(buf, "%s%s", TANKDIR, file);
    if ((f = fopen(buf, "r")) != NULL)
        {
        fclose(f);
        switch (fork())
            {
        case 0:
#ifndef WIN31
            execl(pager, pager, buf, (char *)NULL);
#endif
            fprintf(stderr, "Exec of %s failed\n", pager);
            return 1;
        case -1:
            fprintf(stderr, "Unable to fork process\n");
            return 1;
        default:
#ifndef WIN31
            wait(0);
#endif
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

int getoptionint(s)
char *s;
    {
    char rest[100];
    int num;

    if (sscanf(s, "%d%s", &num, rest) != 1)
        {
        printf("Error in optional argument %s; use -help for help.\n", s);
        exit(0);
        }
    return (num);
    }

/*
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
#define MAXOPTIONS 21
#define OPTIONINT 7
extern const char cbzone_doc_tank_movement[];
extern const char cbzone_doc_firing[];
extern const char cbzone_doc_radar[];
extern const char cbzone_doc_cover[];
extern const char cbzone_doc_scoring[];

static int help_width = 80;

static void set_help_width(void)
    {
    const char *columns = getenv("COLUMNS");
    long value = columns ? strtol(columns, NULL, 10) : 0;
#ifndef WIN32
    struct winsize size;
    if (isatty(STDOUT_FILENO) && ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 &&
        size.ws_col > 0)
        value = size.ws_col;
#endif
    if (value >= 20)
        help_width = value > 100 ? 100 : (int)value;
    }

static void print_wrapped(const char *first_prefix, const char *next_prefix,
                          const char *text)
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

static void print_paragraph(const char *text)
    {
    print_wrapped("", "", text);
    putchar('\n');
    }

static void print_item(const char *name, const char *description)
    {
    char first[64];
    if (help_width < 48)
        {
        print_wrapped("  ", "  ", name);
        print_wrapped("    ", "    ", description);
        return;
        }
    snprintf(first, sizeof(first), "  %-18s", name);
    print_wrapped(first, "                    ", description);
    }

static void print_instruction(const char *name, const char *description)
    {
    print_wrapped("  ", "  ", name);
    print_wrapped("    ", "    ", description);
    putchar('\n');
    }

static const char *program_basename(const char *path)
    {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
    }

static void print_controls(void)
    {
    printf("Controls:\n");
#ifdef CBZONE_TERMINAL
    print_item("R/F", "Left tread forward/reverse");
    print_item("O/K", "Right tread forward/reverse");
    print_item("Arrow keys", "Move the proportional virtual joystick");
    print_item("H/J/L", "Move joystick left/down/right (arrow alternatives)");
    print_item("Ctrl-L", "Redraw the terminal");
#elif defined(CBZONE_MACOS)
    print_item("R/F", "Left tread forward/reverse (hold the key)");
    print_item("O/K", "Right tread forward/reverse (hold the key)");
    print_item("Arrow keys", "Move the proportional virtual joystick");
    print_item("Command-R", "Redraw");
#else
    print_item("Mouse movement", "Steer with the on-screen joystick");
    print_item("Left button", "Fire");
    print_item("Middle button", "Centre controls and stop");
    print_item("Right button", "Toggle steering sensitivity");
    print_item("P/C", "Pause/continue");
    print_item("R", "Redraw");
#endif
#if defined(CBZONE_TERMINAL) || defined(CBZONE_MACOS)
    print_item("Space", "Fire");
    print_item("X", "Centre controls and stop");
    print_item("G", "Toggle steering sensitivity");
    print_item("P", "Pause or resume");
#endif
    print_item("Q", "Quit");
    putchar('\n');
    }

static void print_modern_help(const char *program)
    {
    set_help_width();
    printf("Usage: %s [options]\n\n", program_basename(program));
#ifdef CBZONE_ANAGLYPH
    print_paragraph("Backend: native macOS red/cyan anaglyph stereo window");
#elif defined(CBZONE_STEREO) && defined(CBZONE_MACOS)
    print_paragraph("Backend: native macOS side-by-side stereo");
    print_paragraph("With an extended display, the first non-main screen is "
                    "covered with an aspect-correct SBS image suitable for a "
                    "3D TV. With one display, a resizable development window "
                    "is used instead.");
#elif defined(CBZONE_MACOS)
    print_paragraph("Backend: native macOS Cocoa window");
#elif defined(CBZONE_TERMINAL)
    print_paragraph("Backend: interactive UTF-8 terminal using Unicode Braille "
                    "graphics");
    print_paragraph(
        "A terminal size of 120 by 42 cells or larger is recommended.");
#else
    print_paragraph("Backend: X11");
#endif

    printf("Gameplay options:\n");
    print_item("-original", "Use Atari-style encounter progression (default)");
    print_item("-p, --play", "Free-drive: enemies attack but cannot kill you");
    print_item("-blocks N", "Number of battlefield obstacles (default 8)");
    print_item("-tanks N", "Maximum tanks; selects the custom scheduler");
    print_item("-missiles N", "Maximum missiles; selects the custom scheduler");
    print_item("-landers N", "Maximum landers; selects the custom scheduler");
    print_item("-salvos N", "Player salvo slots (default: enemy maximum)");
    print_item("-coptersonly",
               "Helicopter practice; selects the custom scheduler");
    print_item("-delay N", "Simulation delay from 0 to 10 (default 5)");
    putchar('\n');

    printf("General options:\n");
    print_item("-quiet", "Disable game audio");
    print_item("-version", "Print the historical CBZone version");
    print_item("-h, --help", "Print this help and exit");
#if !defined(CBZONE_TERMINAL) && !defined(CBZONE_MACOS)
    print_item("-scores", "Print the high-score table");
    print_item("-nooutput", "Suppress terminal messages and the MOTD");
    print_item("-mono", "Draw white on black");
    print_item("-cursor", "Show the X11 cursor");
    print_item("-defaultcolormap", "Use the existing X11 colormap");
    print_item("-nofullscreen", "Use a game-sized window");
    print_item("-xrm RESOURCE", "Set an X resource");
    print_item("-help", "Open the complete legacy help file");
#endif
    putchar('\n');

    print_controls();

    printf("Original cabinet player instructions\n");
    print_instruction("Tank movement", cbzone_doc_tank_movement);
    print_instruction("Firing", cbzone_doc_firing);
    print_instruction("Radar and warnings", cbzone_doc_radar);
    print_instruction("Cover and obstacles", cbzone_doc_cover);
    print_instruction("Scoring and bonus tanks", cbzone_doc_scoring);
    }

void parseopt(argc, argv, status) int argc;
char *argv[];
Bool status;
    {
    int i;
    Bool early_exit = False;
    Bool modern_help = False;
    const char *program = argv[0];

    static char *optionnames[] = {
        "-xrm",     "-delay",           "-blocks",
        "-landers", "-tanks",           "-missiles",
        "-salvos",  "-coptersonly",     "-quiet",
        "-scores",  "-original",        "-version",
        "-help",    "-nooutput",        "-mono",
        "-cursor",  "-defaultcolormap", "-nofullscreen",
        "-p",       "--play",           "--help"};

#ifdef WIN32
    // Eric Fogelin: Fixed options (original game, in mono color, quiet)
    opt->mono = True;
    opt->loud = False;

    opt->mblocks = 8;
    opt->mlanders = 1;
    opt->mtanks = 1;
    opt->practice = True;

#else  //X11
    for (argc--, argv++; argc > 0; argc--, argv++)
        {
        if (!strcmp(*argv, "-h") || !strcmp(*argv, "--help"))
            {
            modern_help = True;
            continue;
            }
        for (i = 0; i < MAXOPTIONS; i++)
            if (!strncmp(*argv, optionnames[i], strlen(*argv)))
                break;
        if (i < OPTIONINT)
            {
            argc--;
            argv++;
            }
        switch (i)
            {
        case 0: /* xrm */
            break;
        case 1: /* delay */
            opt->delay = getoptionint(*argv);
            break;
        case 2: /* blocks*/
            opt->mblocks = getoptionint(*argv);
            break;
        case 3: /* landers */
            opt->mlanders = getoptionint(*argv);
            opt->original = False;
            break;
        case 4: /* tanks */
            opt->mtanks = getoptionint(*argv);
            opt->original = False;
            break;
        case 5: /* missiles */
            opt->mmissiles = getoptionint(*argv);
            opt->original = False;
            break;
        case 6: /* salvos */
            opt->msalvos = getoptionint(*argv);
            break;
        case 7: /* copter practice */
            opt->copters = True;
            opt->original = False;
            break;
        case 8: /* quiet mode */
            opt->loud = False;
            break;
        case 9: /* scores only */
            opt->scores = True;
            break;
        case 10: /* original */
            opt->original = True;
            break;
        case 11: /* version */
            opt->version = True;
            break;
        case 12: /* help */
            opt->help = True;
            break;
        case 13: /* nooutput */
            opt->output = False;
            break;
        case 14: /* monocolor */
            opt->mono = True;
            break;
        case 15: /* cursor */
            opt->cursor = True;
            break;
        case 16: /* default colormap */
            opt->defaultcolormap = True;
            break;
        case 17: /* fullscreen */
            opt->fullscreen = False;
            break;
        case 18: /* short free-drive mode */
        case 19: /* long free-drive mode */
            opt->play = True;
            opt->practice = True;
            break;
        case 20: /* modern stdout help */
            modern_help = True;
            break;
            }
        }
#endif //X11

    if (opt->scores || opt->help || opt->version || modern_help)
        early_exit = True;

    if (opt->output)
        {
        pager("cbzone.motd");

        if (opt->scores)
            scores(-1);

        if (opt->help && pager("cbzone.help"))
            printf("Sorry help information not available.\n");
        }

    if (opt->version)
        printf("\nVersion \"%s\"\n", VERSION);

    if (modern_help)
        print_modern_help(program);

    if (early_exit)
#ifdef WIN32
        return;
#else //X11
        exit(0);
#endif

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
#ifdef WIN32
        return;
#else //X11
        exit(1);
#endif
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
