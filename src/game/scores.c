#include "private/cbzn.h"
/*
 * cbzone_scores.c
 *  -- Todd W Mummert, December 1990, CMU
 *
 * RCS Info
 *  $Header: c_scores.c,v 1.1 91/01/12 02:03:36 mummert Locked $
 *
 *  Derived from work I did on our local version of golddig.  Thanks
 *  to Bennet Yee (CMU) for the flock() code.
 */

/*
 * Okay, let's try to clean this up.  The following things may
 * happen:
 *   score < 0:  then the user is just asking for scores.  the score
 *               file should not be changed.
 *   score >= 0: score is either valid, for practice, or played by an
 *               old version.  In all cases, the file should change.
 *
 *   file status:
 *     can be not there
 *            available for reading
 *            available for both reading and writing
 *            not there but can be written
 *
 * we know the following:
 *   whether the game was for practice only.
 *   any scores in the score file WILL be in the correct order.
 *
 *  the format of the score file is as follows:
 *    Version identification
 *    number of games played, followed by number of valid games
 *    scores, one per line w/uid and player's name
 *
 * how should we go about comparing users?
 *  use getuid and cuserid...check both of them since we may be
 *  saving scores over a distributed file system
 *
 * if the game was scoresonly, print to tty if opt->output allows;
 *  else print to X screen.
 */

extern int errno;
int x, y, ydelta;

/*******************************************************************************
*
* scoreLineScreenPrint - draw a score line in the game window
*/

void scoreLineScreenPrint
    (
    pText,                     /* line to display */
    output                     /* output flag from the shared printer interface */
    )                          /* Print to the game screen. */
char *pText;
Bool output;
    {
    (void)output;
    printstring(x, y, pText, strlen(pText));
    y += ydelta;
    }

/*******************************************************************************
*
* scoreLineTerminalPrint - print a score line when terminal output is enabled
*/

void scoreLineTerminalPrint
    (
    pText,                     /* line to display */
    output                     /* whether terminal output is enabled */
    )                          /* print to the parent tty   */
char *pText;
Bool output;
    {
    if (output)
        printf("%s\n", pText);
    }

/*******************************************************************************
*
* scorePromptWait - draw a prompt and wait for a key
*/

void scorePromptWait
    (
    pText,                     /* prompt text */
    c                          /* key to wait for, or zero for any key */
    )                          /* print a string and then */
char *pText;                   /* wait for a character c  */
char c;                        /* to be pressed.  If c==0 */
    {                          /* then any keypress will  */
    y += ydelta;               /* do.                     */
    scoreLineScreenPrint(pText, True);
    waitforkey(c);
    }

/*******************************************************************************
*
* scoresProcess - display the score table and process a completed game
*
* RETURNS: 0 on completion, or 1 when the score table cannot be processed.
*/

LONG scoresProcess
    (
    score                      /* game score, or a negative value to display the table only */
    )
LONG score;
    {
    struct score_struct
        {
        LONG score;
        int uid;
        char name[50];
        struct score_struct *pScoreNext;
        } player, *pScore, *pScoreHead, *pScorePrev;

    FILE *pScoreFile;
    char buf[100];
    char version[100];
    char *pLoginName, *getlogin();
    int i;
    Font fontid;
    int nGames = 0;
    int nScores = 0;
    int nScoreableGames = 0;
    int nPlayerScores = 0;
    int tries = MAX_RETRIES;
    Bool score_printed = False;
    Bool scoresonly = False;
    Bool wrong_version = False;
    Bool file_readable = False;
    Bool file_writeable = False;
    Bool practice = opt->practice;
    struct passwd *pPasswd;
    void (*pScoreLinePrint)
    ();

    version[0] = '\0';
    if (score < 0)
        {
        practice = True;
        scoresonly = True;
        pScoreLinePrint = scoreLineTerminalPrint;
        }
    else
        {
        pScoreLinePrint = scoreLineScreenPrint;
        audioEventEmit(CB_AUDIO_GAME_OVER, 1.0f);
        gprsetclippingactive(False);
        fontid = gprloadfontfile(GAMEOVERFONT);
        gprsettextfont(fontid);
        printstring(165, 300, "GAME OVER", 9);
        fontid = gprloadfontfile(GENERALFONT);
        gprsettextfont(fontid);
        printstring(165, 320, "1986 JSR", 8);
        flushwindow();
        sleep(1);
        clearentirescreen();
        }

    x = 350;
    y = 100;
    ydelta = 15;

    sprintf(buf, "%s%s", TANKDIR, SCOREFILE);
    pScoreFile = fopen(buf, "r"); /* just check if it is there */

    if (pScoreFile == NULL)
        {
        pScoreLinePrint("Score file not readable.", opt->output);
        if (scoresonly)
            return 1;
        else
            {
            pScoreLinePrint("Will try and create new scorefile.", opt->output);
            }
        }
    else
        file_readable = True;

    if (!scoresonly)
        {
        (void)signal(SIGINT, SIG_IGN); /* no leaving this routine */
        (void)signal(SIGHUP, SIG_IGN); /* no how, no way */
        file_writeable = True;
        if (pScoreFile != NULL)
            fclose(pScoreFile);

retry:
        if (file_readable)
            pScoreFile = fopen(buf, "r+");  /* okay, now open for update */
        else
            pScoreFile = fopen(buf, "w");

        if (pScoreFile != NULL)
            {
            if (flock(fileno(pScoreFile), LOCK_EX) < 0)
                {
                if (errno == EWOULDBLOCK && AFS)
                    {
                    fclose(pScoreFile);
                    sleep(AFS_SLEEP);
                    if (tries--)
                        goto retry;
                    }
                pScoreLinePrint("File not lockable, scores will not be saved.",
                                opt->output);
                file_writeable = False;
                }
            }
        else
            {
            pScoreLinePrint("File not writeable, scores will not be saved.",
                            opt->output);
            file_writeable = False;
            }

        /*
         * okay, it's possible we could have closed the file and never
         * reopened it.  Also, we just may not have been able to lock
         * it.  In either case, lets close it again and then open only
         * for reading.
         */
        if (file_readable && !file_writeable)
            {
            if (pScoreFile != NULL)
                fclose(pScoreFile);
            if ((pScoreFile = fopen(buf, "r")) == NULL)
                file_readable = False;
            }
        }

    if (!file_readable && !file_writeable)
        {
        pScoreLinePrint("Scorefile not readable or writeable...Goodbye!",
                        opt->output);
        (void)signal(SIGINT, SIG_DFL); /* this would probably happen */
        (void)signal(SIGHUP, SIG_DFL); /* on exit anyway             */
        if (!scoresonly)
            scorePromptWait("Press any key to continue...", 0);
        return 1;
        }

    if (file_readable)
        {
        if (fgets(version, 200, pScoreFile) && file_writeable)
            {
            version[strlen(version) - 1] = '\0'; /* strip the newline */
            if (strcmp(version, VERSION))
                {
                wrong_version = True;
                pScoreLinePrint("Incorrect version played for this scorefile.",
                                opt->output);
                pScoreLinePrint("Score not valid for inclusion.", opt->output);
                sprintf(buf, "Your version is \"%s\", while", VERSION);
                pScoreLinePrint(buf, opt->output);
                snprintf(buf, sizeof(buf),
                         "  the scorefile version is \"%.60s\"", version);
                pScoreLinePrint(buf, opt->output);
                }
            }

        if (*version == '\0')
            strcpy(version, VERSION);

        if (fgets(buf, 200, pScoreFile))
            sscanf(buf, "%d %d", &nGames, &nScoreableGames);
        pScoreHead = (struct score_struct *)malloc(sizeof(struct score_struct));
        pScore = pScoreHead;

        while (fgets(buf, 200, pScoreFile) && nScores < NUMHIGH)
            if (sscanf(buf, "%ld %d %[^\n]", &pScore->score, &pScore->uid,
                       pScore->name) != 3)
                {
                pScoreLinePrint("Invalid line in score file...Skipping.",
                                opt->output);
                }
            else
                {
                pScore->pScoreNext =
                    (struct score_struct *)malloc(sizeof(struct score_struct));
                pScorePrev = pScore;
                pScore = pScore->pScoreNext;
                nScores++;
                }
        }

    if (nScores)
        pScorePrev->pScoreNext = NULL;
    else
        pScoreHead = NULL;

    if (nGames < nScoreableGames)
        nGames = nScoreableGames;

    if (!scoresonly)
        {
        /*
         * try to get it from the passwd file first, just in case this
         * person su'd from another acct.
         */
        player.uid = getuid();
        player.score = score;
        pPasswd = getpwuid(player.uid);
        if (pPasswd == NULL)
            if ((pLoginName = getlogin()) != NULL)
                strcpy(player.name, pLoginName);
            else
                {
                pScoreLinePrint("Can't find out who you are....bye.",
                                opt->output);
                fclose(pScoreFile);
                (void)signal(SIGINT, SIG_DFL);
                (void)signal(SIGHUP, SIG_DFL);
                if (!scoresonly)
                    scorePromptWait("Press any key to continue...", 0);
                return 1;
                }
        else
            strcpy(player.name, pPasswd->pw_name);

        if (nScores < NUMHIGH || player.score > pScorePrev->score)
            {
            score_printed = True;
            nScores++;

            for (pScore = pScoreHead;
                 pScore != NULL && player.score <= pScore->score;
                 pScorePrev = pScore, pScore = pScore->pScoreNext)
                ;

            player.pScoreNext = pScore;

            if (pScore == pScoreHead)
                pScoreHead = &player;
            else
                pScorePrev->pScoreNext = &player;
            }

        nGames++;
        if (!practice && !wrong_version)
            nScoreableGames++;
        }

    sprintf(buf, "High scores after %d games, %d scoreable:", nGames,
            nScoreableGames);
    pScoreLinePrint(buf, opt->output);
    pScore = pScoreHead;
    while (pScore != NULL)
        {
        if (pScore == &player)
            *buf = '>';
        else
            *buf = ' ';
        sprintf(buf + 1, "%-20s %8ld", pScore->name, pScore->score);
        pScoreLinePrint(buf, opt->output);

        if (((wrong_version || practice) && pScore == &player) ||
            (pScore->uid == player.uid && !strcmp(player.name, pScore->name) &&
             ++nPlayerScores > INDIVIDUAL_SCORES))
            {
            nScores--;
            if (pScore == pScoreHead)
                pScoreHead = pScore->pScoreNext;
            else
                pScorePrev->pScoreNext = pScore->pScoreNext;
            }
        else
            pScorePrev = pScore;
        pScore = pScore->pScoreNext;
        }

    if (!scoresonly && !score_printed)
        {
        pScoreLinePrint("...", opt->output);
        sprintf(buf, ">%-20s %8ld", player.name, player.score);
        pScoreLinePrint(buf, opt->output);
        }

    if (file_writeable)
        {
        rewind(pScoreFile);
        fprintf(pScoreFile, "%s\n", version);
        fprintf(pScoreFile, "%d %d\n", nGames, nScoreableGames);
        for (pScore = pScoreHead, i = 0; pScore != NULL && i < NUMHIGH;
             pScore = pScore->pScoreNext, i++)
            fprintf(pScoreFile, "%ld %d %s\n", pScore->score, pScore->uid,
                    pScore->name);
        if (practice)
            {
            y += ydelta;
            pScoreLinePrint("Your game was for practice only...", opt->output);
            pScoreLinePrint("For a valid score use:  cbzone [-q] [-d 0-5]",
                            opt->output);
            }
        }

    fclose(pScoreFile);
    (void)signal(SIGINT, SIG_DFL);
    (void)signal(SIGHUP, SIG_DFL);

    if (!scoresonly)
        scorePromptWait("Press any key when ready...", 0);

    return 0;
    }
