/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2002 Jos Visser <josv@osp.nl>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* This file contains the system dependent routines for Win32 */
/* Window and OpenGL support added by Gary Lake. */

#include <windows.h>
#include <errno.h>
#include <time.h>
#include <gl/gl.h>

#include "pdcglob.h"
#include "pdcmisc.h"
#include "pdcext.h"
#include "pdcexec.h"

#include "font.h"

#define MAIN_WINDOW_CLASS_NAME      "MainWindow"
#define MAIN_WINDOW_TITLE           "OpenComal"

#define SCREEN_WIDTH               640
#define SCREEN_HEIGHT              600
#define MAX_ROWS                    50
#define MAX_COLUMNS                 80

#define FONT_TEX_WIDTH          256.0f
#define FONT_TEX_HEIGHT         256.0f
#define CHAR_TEX_WIDTH            8.0f
#define CHAR_TEX_HEIGHT          11.0f
#define CHAR_TEX_SPACING          2.0f

#define FONT_POINT_SIZE           8.0f
#define FONT_ASPECT_RATIO       1.375f
#define LINE_SPACING              1.0f

#define CURSOR_BLINK                 4      /* Cursor Blinks per second. */
#define CURSOR_CHAR                ' '

#define MAX_CHAR_STYLES            255

typedef struct
{
    float Red;
    float Green;
    float Blue;
    unsigned char Inverse;
    unsigned char Bold;
    unsigned char Italic;
    unsigned char Underlined;
} CharacterStyle;

/* Some sample character styles. */
PRIVATE const CharacterStyle csBackground    = {0.24f, 0.19f, 0.64f, 0, 0,
0, 0};
PRIVATE const CharacterStyle csSystemNormal  = {0.49f, 0.44f, 0.86f, 0, 0,
0, 0};
PRIVATE const CharacterStyle csSystemInverse = {0.49f, 0.44f, 0.86f, 1, 0,
0, 0};

/* Array of character style pointers referenced by formatting in console
text. */
PRIVATE CharacterStyle *TextStyle[255];

/* Console text array of 16-bit shorts, lower byte for character code, upper
byte for formatting. */
PRIVATE unsigned char ConsoleText[MAX_ROWS][MAX_COLUMNS][2];

PRIVATE int EscapeFlag = 0;
PRIVATE int CursorRow = 0, CursorCol = 0;
PRIVATE int CurrentStyle = 0;
PRIVATE int PageDisplay = 0;

PRIVATE clock_t CurrentTime = 0;
PRIVATE clock_t PrevTime = 0;

#ifdef TURBOC
#include <dir.h>
#else
#include <direct.h>     /* MSC++ Compiler. */
PUBLIC int getdisk (void)
{
    return (_getdrive() - 1);
}
PUBLIC int setdisk (int drive)
{
    return (_chdrive (drive + 1));
}
#endif

PRIVATE int getkey (int *vkey);

PRIVATE int CurrentChar = 0;
PRIVATE int CurrentKey = 0;
PRIVATE int InsertMode = 0;

WNDCLASSEX  MainWindowClass;                /* Base class of main window. */
HWND        MainWindowHandle = NULL;        /* Handle to main window. */
HDC         MainWindowDC;                   /* Main window device context.
*/
DWORD       MainWindowStyle =
                WS_OVERLAPPED |             /* Title bar with 3D borders. */
                WS_SYSMENU | WS_CAPTION |   /* Icon in upper left corner
(requires text caption). */
                WS_MINIMIZEBOX |            /* Minimize window gadget
active. */
                WS_VISIBLE;                 /* Window is immediately visible
upon creation. */
RECT        MainWindowRect;                 /* Application window
dimensions. */
int         MainWindowActive = FALSE;       /* Main window active vs. lost
focus, minimized, etc. */

RECT        DesktopRect;                    /* Windows desktop dimensions.
*/
int         DesktopDepth;                   /* Bit-depth of desktop display.
*/

HGLRC       RenderContext;                  /* OpenGL render context. */

unsigned int glxFontTextureHandle;

LRESULT WINAPI MsgProc (HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
    switch (msg)
    {
        /* Window active state has been changed. */
        case WM_ACTIVATE:
            if ((wParam == WA_ACTIVE) || (wParam == WA_CLICKACTIVE))
                MainWindowActive = TRUE;
//            else
//                MainWindowActive = FALSE;
            //SyncAcquire(DIMouse);
            //SyncAcquire(DIKeyboard);
            break;

        case WM_DESTROY:
            //ShutDown();
            PostQuitMessage (0);
            return 0;

        /* Message generated when key is pressed, including control, alt,
shift, etc. */
        case WM_KEYDOWN:
            CurrentKey = wParam;
            break;

            //    case VK_ESCAPE:
            //        PostMessage (hWnd, WM_CLOSE, 0, 0);
            //        break;

        /* Windows translates raw key(s) into character, including extended
character set. */
        case WM_CHAR:
            CurrentChar = wParam;
            break;
    }

    /* Unhandled messages are passed to the system through the default
window handler. */
    return DefWindowProc (hWnd, msg, wParam, lParam);
}

/* Unpack RLE texture data into bitmap. */
PRIVATE int UnpackFont (unsigned char *Bitmap)
{
    unsigned char *src0, *src1, *dest0, *dest1;
    unsigned char *UnpackBuffer[3];
    int status = 0, val, run, shift, i, j;

    /* Allocate memory for temporary buffers to unpack font texture data. */
    for (i = 0; i < 3; i++)
    {
        if (!(UnpackBuffer[i] = (unsigned char *) malloc ((int)
(FONT_TEX_WIDTH * FONT_TEX_HEIGHT))))
            goto UnpackFontExit;
    }

    /* Unpack packed RLE date for background (0) bits of alpha channel
texture (layer 0). */
    src0 = (unsigned char *) Font_Layer0;
    dest0 = UnpackBuffer[0];
    shift = 1;
    while (src0 < (Font_Layer0 + FONT_LAYER0_SIZE))
    {
        if (((*src0 & 0xf) == 0xb) && ((*(src0 + (1 - shift)) >> 4) == 0xb))
        {
            *(dest0++) = 0;
        }
        else if (((*src0 & 0xf) == 0xd) && ((*(src0 + (1 - shift)) >> 4) ==
0xd))
        {
            for (i = 0; i < 4; i++)
                *(dest0++) = 2 << (i & 0x1);
        }
        else
        {
            if (((*src0 >> (shift << 2)) & 0xf) == 0)
            {
                src0 += (1 - shift);
                *(dest0++) = (*src0 << (shift << 2)) | (*(src0 + shift) >>
(shift << 2));
            }
            else
            {
                *(dest0++) = (*src0 >> (shift << 2)) & 0xf;
                src0 -= shift;
            }
            shift = 1 - shift;
        }
        src0++;
    }

    /* Unpack packed RLE date for foreground (1) bits of alpha channel
texture (layer 1). */
    src1 = (unsigned char *) Font_Layer1;
    dest1 = UnpackBuffer[1];
    shift = 1;
    while (src1 < (Font_Layer1 + FONT_LAYER1_SIZE))
    {
        if (((*src1 & 0xf) == 0) && (shift == 0))
        {
            src1++;
            *(dest1++) = *(src1++);
        }
        else
        {
            *(dest1++) = (*src1 >> (shift << 2)) & 0xf;
            src1 += (1 - shift);
        }
        shift = 1 - shift;
    }

    src1 = UnpackBuffer[1];
    dest0 = UnpackBuffer[2];
    while (src1 < dest1)
    {
        val = *(src1++);
        run = *(src1++);

        for (i = 0; i < run; i++)
            *(dest0++) = val;
    }

    /* Unpack combined font layer data using a second RLE pass. */
    src0 = UnpackBuffer[0];
    src1 = UnpackBuffer[2];
    dest1 = Bitmap;
    while (src1 < dest0)
    {
        if (*src0 == 0)
        {
            src0++;
            run = *(src0++) * 255;
            run += *(src0++);
        }
        else
            run = *(src0++);

        for (i = 0; i < run; i++)
        {
            for (j = 1; j < 5; j++)
                *(dest1++) = 255 * (1 - (j >> 2));
        }

        run = *(src1++);
        for (i = 0; i < run; i++)
        {
            for (j = 0; j < 4; j++)
                *(dest1++) = 255;
        }
    }

    /* Clear remaining texels in destination bitmap. */
    while (dest1 < (Bitmap + (int) (FONT_TEX_WIDTH * FONT_TEX_HEIGHT) * 4))
    {
        for (j = 1; j < 5; j++)
            *(dest1++) = 255 * (1 - (j >> 2));
    }
    status = 1;

    /* Free temporary texture unpack buffers. */
    UnpackFontExit:
    {
        for (i = 0; i < 3; i++)
        {
            if (UnpackBuffer[i])
                free (UnpackBuffer[i]);
        }
    }

    return status;
}

/* Generate OpenGL texture from font bitmap and bind to global texture
handle. */
PRIVATE int glxLoadFontTexture (void)
{
    unsigned char *Bitmap;
    int status = 0;

    /* Allocate memory for 32-bit RGBA bitmap. */
    if (!(Bitmap = (unsigned char *) malloc (((int) (FONT_TEX_WIDTH *
FONT_TEX_HEIGHT)) * 4)))
        goto glxLoadFontTextureExit;

    /* Unpack RLE texture data into bitmap. */
    if (!(UnpackFont (Bitmap)))
        goto glxLoadFontTextureExit;

    /* Generate OpenGL texture from bitmap using point-sampled (nearest
texel) filtering. */
    glGenTextures (1, &glxFontTextureHandle);
    glBindTexture (GL_TEXTURE_2D, glxFontTextureHandle);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexImage2D (GL_TEXTURE_2D, 0, 4, (int) FONT_TEX_WIDTH, (int)
FONT_TEX_HEIGHT, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, Bitmap);
    status = 1;

    glxLoadFontTextureExit:
    {
        if (Bitmap)
            free (Bitmap);
    }

    return status;
}

/* Adjust OpenGL drawing area to specified width and height. */
void glxSetDisplaySize (int Width, int Height)
{
    /* Set the viewport to the full window dimensions. */
    glViewport (0, 0, Width, Height);

    /* Select the projection matrix and reset to identity. */
    glMatrixMode (GL_PROJECTION);
    glLoadIdentity();

    /* Select the model view matrix and reset to identity. */
    glMatrixMode (GL_MODELVIEW);
    glLoadIdentity();
}

/* Initialize OpenGL renderer. */
void glxInitializeGraphics (void)
{
    glxLoadFontTexture();

    /* Enable 2D texture support and smooth shading. */
    glEnable (GL_TEXTURE_2D);
    glShadeModel (GL_SMOOTH);

    /* Set background color and far clipping plane depth. */
    glClearColor (csBackground.Red, csBackground.Green, csBackground.Blue,
0.0f);
    glClearDepth (1.0f);

    /* Enable polygon depth testing with comparison mode less-than or equal.
*/
    glEnable (GL_DEPTH_TEST);
    glDepthFunc (GL_LEQUAL);

    return;
}

/* These values could be read from an '.ini' file, pulldown menu, or 'font'
file in the future. */
PRIVATE const float usize = CHAR_TEX_WIDTH + CHAR_TEX_SPACING;
PRIVATE const float vsize = CHAR_TEX_HEIGHT + CHAR_TEX_SPACING;
PRIVATE const float width = FONT_TEX_WIDTH;
PRIVATE const float height = FONT_TEX_HEIGHT;
PRIVATE const float space = CHAR_TEX_SPACING;
PRIVATE const float xsize = FONT_POINT_SIZE;
PRIVATE const float ysize = FONT_ASPECT_RATIO * FONT_POINT_SIZE;
PRIVATE const float lspace = LINE_SPACING;

PRIVATE void glxDrawChar (int c, int row, int col)
{
    float uoff, voff, uleft, uright, vtop, vbottom;
    float xleft, xright, ytop, ybottom;
    int mod;

    /* Calculate offsets into font texture. */
    mod = (int) (width / usize);
    uoff = (float) (c % mod);
    voff = (float) (c / mod);

    uleft = (uoff * usize) / width;
    uright = ((uoff + 1.0f) * usize - space) / width;
    vtop = 1.0f - (voff * vsize) / height;
    vbottom = 1.0f - ((voff + 1.0f) * vsize - space) / height;

    /* Calculate screen position (coords. range from -1 to +1, size must be
multiplied by 2. */
    xleft = (2.0f * (float) col * xsize) / (float) SCREEN_WIDTH;
    xright = (2.0f * (float) (col + 1) * xsize) / (float) SCREEN_WIDTH;
    ytop = 2.0f - (2.0f * (float) row * (ysize + lspace)) / (float)
SCREEN_HEIGHT;
    ybottom = 2.0f - (2.0f * ((float) (row + 1) *
        (ysize + lspace) - lspace)) / (float) SCREEN_HEIGHT;

    /* Lower left vertex. */
    glTexCoord2f (uleft, vbottom);
    glVertex3f (xleft, ybottom, 0.0f);

    /* Upper left vertex. */
    glTexCoord2f (uleft, vtop);
    glVertex3f (xleft, ytop, 0.0f);

    /* Lower right vertex. */
    glTexCoord2f (uright, vbottom);
    glVertex3f (xright, ybottom, 0.0f);

    /* Upper right vertex. */
    glTexCoord2f (uright, vtop);
    glVertex3f (xright, ytop, 0.0f);
}

PRIVATE void glxSetStyle (const CharacterStyle *pStyle)
{
    if (pStyle->Inverse)
        glBlendFunc (GL_ONE_MINUS_SRC_ALPHA, GL_SRC_ALPHA);
    else
        glBlendFunc (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f (pStyle->Red, pStyle->Green, pStyle->Blue, 1.0f);
}

/* Render the OpenGL scene. */
PRIVATE int glxDrawScene (void)
{
    static int ShowCursor = 0, CursorCount = 0;
    int row, col, oldstyle;

    /* Clear the framebuffer and zbuffer. */
    glClear (GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* Reset the modelview matrix and translate the camera to screen center
(range -1.0 to +1.0). */
    glLoadIdentity();
    glTranslatef (-1.0f, -1.0f, 0.0f);

    /* Set the texture source to the global font texture. */
    glBindTexture (GL_TEXTURE_2D, glxFontTextureHandle);

    /* Enable alpha blending for font. */
    glEnable(GL_BLEND);

    oldstyle = ConsoleText[0][0][1];
    glxSetStyle (TextStyle[oldstyle]);

    for (row = 0; row < MAX_ROWS; row++)
    {
        int strip = FALSE;

        // Quad order is top-left, top-right, bottom-right, bottom-left
        for (col = 0; col < MAX_COLUMNS; col++)
        {
            CharacterStyle *pStyle;
            int value, style;

            value = ConsoleText[row][col][0];
            style = ConsoleText[row][col][1];
            pStyle = TextStyle[style];

            /* Any style of space other than inverse and bold can be treated
as empty. */
            if ((value == 0x20) && (!((TextStyle[style]->Inverse) ||
(TextStyle[style]->Underlined))))
                value = 0;

            if ((value >= 0x20) && (value <= 0xFF))
            {
                if (value == 0x20)
                    value = 0x100;    //0x100 is char 256, a blank space
                else
                    value -= 0x20;

                if (strip)
                {
                    if (style != oldstyle)
                    {
                        glEnd();
                        glxSetStyle (pStyle);
                        glBegin (GL_TRIANGLE_STRIP);
                    }
                }
                else
                {
                    if (style != oldstyle)
                        glxSetStyle (pStyle);
                    glBegin (GL_TRIANGLE_STRIP);
                    strip = TRUE;
                }
                oldstyle = style;
            }
            else
            {
                value = 0x0;
                if (strip)
                {
                    glEnd();
                    strip = FALSE;
                    continue;
                }
            }

            glxDrawChar (value, row, col);
        }

        if (strip)
            glEnd();
    }

    if (ShowCursor)
    {
        glxSetStyle (&csSystemNormal);
        glBegin (GL_TRIANGLE_STRIP);
        glxDrawChar ((CURSOR_CHAR - 0x20), CursorRow, CursorCol);
        glEnd();
    }

    CurrentTime = clock();
    if (CurrentTime >= (PrevTime + (long) ((float) CLOCKS_PER_SEC / (float)
CURSOR_BLINK)))
    {
        PrevTime = CurrentTime;
        ShowCursor = 1 - ShowCursor;
    }

    return TRUE;
}

PRIVATE int conput (char c)
{
    static int linecount = 0;
    int wrap = 0;

    switch (c)
    {
        case 0xA:   /* New line. */
        {
            int key;

            CursorCol = 0;
            CursorRow++;

            if (++linecount == 10)
            {
                /* Update the display and give a chance to user to 'break'.
*/
                getkey (&key);
                linecount = 0;
            }
            break;
        }
        case 0x8:   /* Backspace. */
        {
            char *cptr = &ConsoleText[CursorRow][CursorCol][0];
            while (*cptr)
            {
                *(cptr++) = *(cptr + 2);
                *(cptr++) = *(cptr + 2);
            }
            break;
        }
        default:
            ConsoleText[CursorRow][CursorCol][0] = c;
            ConsoleText[CursorRow][CursorCol][1] = CurrentStyle;
            CursorCol++;
            break;
    }

    if (CursorCol >= MAX_COLUMNS)
    {
        CursorCol = 0;
        CursorRow++;
        wrap = 1;
    }

    if (CursorRow >= MAX_ROWS)
    {
        int Row;

        for (Row = 0; Row < (MAX_ROWS - 1); Row++)
        {
            memcpy (&ConsoleText[Row][0][0], &ConsoleText[Row + 1][0][0],
MAX_COLUMNS * 2);
        }

        memset (&ConsoleText[MAX_ROWS - 1][0][0], 0, MAX_COLUMNS * 2);
        CursorRow = MAX_ROWS - 1;
    }

	return wrap;
}

PRIVATE void conprint (char *str, ...)
{
    /* Allocate memory for expanded text string. */
    char *ptr, *buf = (char *) malloc (strlen (str) * 8);

    vsprintf (buf, str, (char *) &str + sizeof (str));

    for (ptr = buf; *ptr; ptr++)
        conput (*ptr);

    free (buf);
}

PUBLIC void sys_quit()
{
    /* Deleting the main window class closes the window and destroys the
graphics device. */
    UnregisterClass (MAIN_WINDOW_CLASS_NAME, MainWindowClass.hInstance);
}

PUBLIC void sys_init()
{
    PIXELFORMATDESCRIPTOR PixelFormatDesc;  /* Windows pixel format
descriptor. */
    HDC DesktopDC;                          /* Desktop device context. */
    int i;

    /* Initialize OpenComal external calling routines. */
	ext_init();

    /* Clear the text editor page. */
    memset (ConsoleText, 0, sizeof (ConsoleText));

    /* Set default texture styles. */
    TextStyle[0] = (CharacterStyle *) &csSystemNormal;
    TextStyle[1] = (CharacterStyle *) &csSystemInverse;
    for (i = 2; i < MAX_CHAR_STYLES; i++)
        TextStyle[i] = (CharacterStyle *) &csSystemNormal;

    /* Minimize the parent (shell) window. */
    CloseWindow (GetForegroundWindow());

    /* Grab the desktop device contect, acquire display information, and
release. */
    DesktopDC = GetDC (NULL);
    {
        DesktopRect.left = DesktopRect.top = 0;
        DesktopRect.right = GetDeviceCaps (DesktopDC, HORZRES);
        DesktopRect.bottom = GetDeviceCaps (DesktopDC, VERTRES);
        DesktopDepth = GetDeviceCaps (DesktopDC, PLANES) * GetDeviceCaps
(DesktopDC, BITSPIXEL);
    }
    ReleaseDC (NULL, DesktopDC);

    /* Create the simplest and highest performance window class.  Use parent
window's device    */
    /* context to prevent a new clipper from being created and set
background brush to NULL.    */
    memset (&MainWindowClass, 0, sizeof (WNDCLASSEX));
    MainWindowClass.cbSize = sizeof (WNDCLASSEX);               /* Size of
WNDCLASSEX required. */
    MainWindowClass.style = CS_PARENTDC;                        /* Share
parent device context. */
    MainWindowClass.lpfnWndProc = MsgProc;                      /* Window
message handler. */
    MainWindowClass.hInstance = GetModuleHandle (NULL);         /* Get root
module handle. */
    MainWindowClass.hIcon = LoadIcon (NULL, IDI_APPLICATION);   /* Use
default application icon. */
    MainWindowClass.hCursor = LoadCursor (NULL, IDC_ARROW);     /* Use arrow
for mouse cursor. */
    MainWindowClass.lpszClassName = MAIN_WINDOW_CLASS_NAME;     /* Class
string name (handle). */

    /* Register the main window class. */
    if (RegisterClassEx (&MainWindowClass) == 0)
        printf ("RegisterClassEx() failed.\n");

    /* Re-calculate the size of specified window including dimensions of
title, border, etc. */
    MainWindowRect.left = MainWindowRect.top = 0;
    MainWindowRect.right = SCREEN_WIDTH;
    MainWindowRect.bottom = SCREEN_HEIGHT;
    AdjustWindowRectEx (&MainWindowRect, MainWindowStyle, FALSE, 0);

    /* Create the application window (derived from the main window class).
*/
    if ((MainWindowHandle = CreateWindowEx (
            0,                                                  /* Extended
window style settings. */
            MAIN_WINDOW_CLASS_NAME,                             /*
Registered window class name. */
            MAIN_WINDOW_TITLE,                                  /* Text
displayed on title bar. */
            MainWindowStyle,                                    /* Window
style settings. */
            (DesktopRect.right - (MainWindowRect.right -
                MainWindowRect.left))/ 2 + MainWindowRect.left, /* Window X
origin (centered). */
            (DesktopRect.bottom - (MainWindowRect.bottom -
                MainWindowRect.top)) / 2 + MainWindowRect.top,  /* Window Y
origin (centered). */
            (MainWindowRect.right - MainWindowRect.left),       /* Window
width. */
            (MainWindowRect.bottom - MainWindowRect.top),       /* Window
height. */
            NULL,                                               /* Parent
window handle. */
            NULL,                                               /* Window
menu handle. */
            MainWindowClass.hInstance,                          /* Instance
handle of window. */
            NULL)) == NULL)                                     /* Window
lparam from parent. */
        printf ("CreateWindowEx() failed.\n");

    /* Window becomes active upon creation. */
    MainWindowActive = TRUE;

    /* Fill out a pixel format descriptor to be used by Windows to create an
OpenGL render target. */
    memset (&PixelFormatDesc, 0, sizeof (PIXELFORMATDESCRIPTOR));
    PixelFormatDesc.nSize = sizeof (PIXELFORMATDESCRIPTOR);     /* Size of
PIXELFORMATDESCRIPTOR. */
    PixelFormatDesc.nVersion = 1;                               /* Version,
should be set to 1. */
    PixelFormatDesc.dwFlags =                                   /* Pixel
format flags. */
        PFD_DRAW_TO_WINDOW |                                    /* Supports
rendering to a window. */
        PFD_SUPPORT_OPENGL |                                    /* Format
supports OpenGL. */
        PFD_DOUBLEBUFFER,                                       /* Format
supports double-buffering. */
    PixelFormatDesc.iPixelType = PFD_TYPE_RGBA,                 /* Pixel
format is standard RGBA. */
    PixelFormatDesc.cColorBits = (unsigned char) DesktopDepth;  /* Bit-depth
of requested surface. */
    PixelFormatDesc.cDepthBits = 16;                            /* Depth of
z-buffer. */
    PixelFormatDesc.dwLayerMask = PFD_MAIN_PLANE;               /* Rendering
destination. */

    /* Grab the newly created window's device contect, register OpenGL
settings, and release. */
    MainWindowDC = GetDC (MainWindowHandle);
    {
        int PixelFormat;

        /* Request a pixel format that supports OpenGL rendering and set
this for the main window. */
        if ((PixelFormat = ChoosePixelFormat (MainWindowDC,
&PixelFormatDesc)) <= 0)
            printf ("ChoosePixelFormat() failed.\n");
        if (SetPixelFormat (MainWindowDC, PixelFormat, &PixelFormatDesc) <=
0)
            printf ("SetPixelFormat() failed.\n");

        /* Create an OpenGL render context matching the main window format
and activate it. */
        if ((RenderContext = wglCreateContext (MainWindowDC)) == NULL)
            printf ("wglCreateContext() failed.\n");
        if (wglMakeCurrent (MainWindowDC, RenderContext) == FALSE)
            printf ("wglMakeCurrent() failed.\n");
    }
    //ReleaseDC (MainWindowHandle, MainWindowDC);  // release at shutdown

    /* Set the OpenGL display size to the default dimensions and set up the
renderer. */
    glxSetDisplaySize (SCREEN_WIDTH, SCREEN_HEIGHT);
    glxInitializeGraphics();
}

PUBLIC void sys_tini()
{
	ext_tini();
}

PUBLIC void sys_setpaged (int flag)
{
    PageDisplay = flag;
}

PUBLIC int sys_system(char *cmd)
{
	return system(cmd);
}

PUBLIC char *sys_unit_string()
{
	static char buf[3];
	int disk=getdisk();

	buf[0]=disk+'A';
	buf[1]=':';
	buf[2]=0;

	return buf;
}

PUBLIC void sys_unit(char *drive)
{
	if (*drive>='A' && *drive<='Z')
		setdisk(*drive-'A');
	else if (*drive>='a' && *drive<='z')
		setdisk(*drive-'a');
	else
		run_error(SYS_ERR,"Illegal UNIT specification '%s'",drive);
}

PUBLIC char *sys_dir_string()
{
	static int buf_size=1024;
	static char *buf=0;

	while (1==1) {
		if (!buf) buf=malloc(buf_size);

		if (getcwd(buf,buf_size)!=NULL) return buf;

		if (errno==ERANGE) { /* buffer too small */
			buf_size+=1024;
			free(buf);
			buf=0;
		} else
			run_error(DIRS_ERR,strerror(errno));
	}
}

PUBLIC void sys_dir (char *pattern)
{
    const char cur[2] = ".";
    char *fname, *envar, *buf;
    FILE *fdir;
    long l;

	/* Check environment variable for temp directory, otherwise use
current dir. */
	if (!(envar = getenv ("TEMP")))
		envar = (char*) cur;

	fname = (char *) malloc (strlen (envar) + 16);
	sprintf (fname, "%s\\%s", envar, "_oc_dir.txt");

    /* Call the "dir" command rather than writing a custom directory
printing routine. */
    buf = (char *) malloc (strlen (pattern) + strlen(fname) + 16);
	sprintf (buf, "dir %s > \"%s\"", pattern, fname);
	system (buf);

    /* Read directory output from re-directed file. */
    fdir = fopen (fname, "rb");
    fseek (fdir, 0, SEEK_END);
    l = ftell (fdir);
    buf = (char *) realloc (buf, (l + 1));
    fseek (fdir, 0, SEEK_SET);
    fread (buf, 1, l, fdir);

	/* Display contents of directory to console. */
	*(buf + l) = 0;
    sys_setpaged (TRUE);
    sys_put (MSG_PROGRAM, buf, -1);
    sys_setpaged (FALSE);

	/* Clean up. */
	fclose (fdir);
	remove (fname);
    free (buf);
	free (fname);
}

PUBLIC void sys_rand (long *result, long *max)
{
	*result = rand();
	*max = RAND_MAX;
}

PUBLIC int sys_escape()
{
    if (EscapeFlag)
    {
        EscapeFlag = FALSE;
        return TRUE;
	}

    return FALSE;
}

PRIVATE void gotoxy (int x, int y)
{
    if (y < 0)
        CursorRow = 0;
    else if (y >= MAX_ROWS)
        CursorRow = MAX_ROWS - 1;
    else
        CursorRow = y;

    if (x < 0)
        CursorCol = 0;
    else
    {
        CursorCol = x % MAX_COLUMNS;
        CursorRow += (x / MAX_COLUMNS);
    }
}

PRIVATE void getxy (int *x, int *y)
{
    *y = CursorRow;
    *x = CursorCol;
}

PRIVATE void page()
{
    /* Clear the text editor page and return cursor to home. */
    memset (ConsoleText, 0, sizeof (ConsoleText));
    gotoxy (0, 0);
}

PRIVATE void clearline()
{
    memset (&ConsoleText[CursorRow][0], 0, MAX_COLUMNS * 2);
}

PUBLIC void sys_put (int stream, char *buf, long len)
{
    int PrevStyle = CurrentStyle;
    static int page_line_count = 0;

    ext_put (stream, buf, len);

    if (stream == MSG_ERROR)
        CurrentStyle = 1;

    for (; len && *buf; len--, buf++)
    {
        conput (*buf);

        if (CursorRow < (MAX_ROWS - 1))
            page_line_count = MAX_ROWS - 1;
        else if (*buf == '\n')
        {
            if (++page_line_count > 20)
                page_line_count = 0;
        }

        if (PageDisplay && (CursorRow >= (MAX_ROWS - 1)) && (page_line_count
>= 20))
        {
            char c;

            page_line_count = 0;
            CurrentStyle = 1;
            gotoxy (0, CursorRow);
            conprint ("   Press SPACE to page, \x60Q' to quit, any other key
to advance.  ");
            CurrentStyle = PrevStyle;

            c = getkey (NULL);
            clearline();
            gotoxy (0, CursorRow);
            if ((c == 'q') || (c == 'Q'))
            {
                EscapeFlag = TRUE;
                PageDisplay = FALSE;
                break;
            }
            else if (c == ' ')
            {
                page();
                if (*buf != '\n')
                    conput (*buf);
            }
        }
    }

    CurrentStyle = PrevStyle;
}

PUBLIC void sys_page (FILE * f)
{
	if (f)
		ext_page();
	else
		page();
}

PUBLIC void sys_cursor (FILE * f, long x, long y)
{
	if (f)
		return;

    gotoxy (x + 1, y + 1);
}

PUBLIC void sys_nl (int stream)
{
	ext_nl();
    conput ('\n');
}

PUBLIC void sys_screen_readjust()
{
}

/* Get raw keyboard input and copy to virtual key if provided, return
translated character. */
/* If virtual key is NULL, return only after printable character has been
entered. */
PRIVATE int getkey (int *vkey)
{
    MSG msg;    /* Windows message for dispatch. */
    int c, k;

    memset (&msg, 0, sizeof (msg));
    while (msg.message != WM_QUIT)
    {
        /* Check for queued Windows messages (non-blocking), remove after
processing. */
        if (PeekMessage (&msg, NULL, 0U, 0U, PM_REMOVE))
        {
            /* Dispatch messages.. Invoke window MsgProc(). */
            TranslateMessage (&msg);
            DispatchMessage (&msg);
        }
        else if (MainWindowActive)
        {
            k = CurrentKey;
            CurrentKey = 0;

            c = CurrentChar;
            CurrentChar = 0;

            glxDrawScene();
            SwapBuffers (MainWindowDC);

            if (vkey)
            {
                *vkey = k;
                return (c);
            }
            else
            {
                if (c)
                    return (c);
            }
        }
	}

    return -1;
}

PUBLIC int sys_yn (int stream, char *s)
{
	char c;

    my_printf (MSG_DIALOG, 0, s);

    c = getkey (NULL);
    if (c == 'y' || c == 'Y')
        return 1;
    else
    {
        conput ('\n');
        return 0;
    }
}

// setpaged(true/false) turns scrolling on/off
PRIVATE int do_get (int stream, char *line, int maxlen, char *prompt, int
cursor)
{
    int key, i, j;
    int orig_row, orig_col;
    char c;

    /* Print prompt characters, mark origin of line. */
    if (prompt)
        my_printf (stream, 0, prompt);
    orig_row = CursorRow;
    orig_col = CursorCol;

    /* Adjust cursor position to zero-based offset. */
    if ((--cursor) < 0)
        cursor = 0;

    /* Print existing text held in line buffer. */
    for (i = 0; line[i]; i++)
        conput (line[i]);

    /* Move cursor to offset specified. */
    gotoxy ((orig_col + cursor), orig_row);
    i = cursor;

    /* Read user input from keyboard. */
    while (TRUE)
    {
        if (sys_escape())
            return 1;

        c = getkey (&key);
        if (key == VK_CONTROL)
        {
            /* If control key is registered, check for CTRL-C combination.
*/
            if ((c = key = getkey (NULL)) == 0x3)
            {
                EscapeFlag = TRUE;
                for (; line[i] && (i < (maxlen - 1)); i++) ; /* EMPTY */
                gotoxy (orig_col + i, orig_row);
                conput ('\n');
            }
        }

        switch (key)
        {
            case VK_BACK:
                if (i > 0)
                {
                    gotoxy (orig_col + (--i), orig_row);
            case VK_DELETE:
                    for (j = i; line[j] && (j < (maxlen - 1)); j++)
                        line[j] = line[j + 1];
                    conput (0x8);
                }
                break;
            case VK_INSERT:
                InsertMode = 1 - InsertMode;
                break;
            case VK_LEFT:
                if (i > 0)
                    gotoxy ((orig_col + (--i)), orig_row);
                break;
            case VK_RIGHT:
                if (line[i] && (i < (maxlen - 1)))
                    gotoxy ((orig_col + (++i)), orig_row);
                break;
            case VK_DOWN:
                for (j = i; line[j] && (j < (maxlen - 1)); j++) ; /* EMPTY
*/
                if ((i + MAX_COLUMNS) <= j)
                {
                    i += MAX_COLUMNS;
                    gotoxy (orig_col + i, orig_row);
                }
                break;
            case VK_UP:
                if ((i - MAX_COLUMNS) >= 0)
                {
                    i -= MAX_COLUMNS;
                    gotoxy (orig_col + i, orig_row);
                }
                break;
            case VK_HOME:
                i = 0;
                gotoxy (orig_col, orig_row);
                break;
            case VK_END:
            case VK_RETURN:
                for (; line[i] && (i < (maxlen - 1)); i++) ; /* EMPTY */
                gotoxy (orig_col + i, orig_row);

                if (key == VK_RETURN)
                {
                    conput ('\n');
                    return 0;
                }
                break;
            default:
                if (c >= ' ')
                {
                    if (i < (maxlen - 1))
                    {
                        if (InsertMode)
                        {
                            for (j = i; line[j] && (j < (maxlen - 1)); j++)
; /* EMPTY */
                            if (j == (maxlen - 1))
                                break;
                            for (; j >= i; j--)
                            {
                                line[j + 1] = line[j];
                                gotoxy (orig_col + j + 1, orig_row);
                                conput (line[j]);
                            }
                            gotoxy (orig_col + i, orig_row);
                        }
                        else if (line[i] == 0)
                            line[i + 1] = 0;

                        line[i++] = c;
                        conput (c);
                    }
                }
                break;
        }
    }

    return 1;
}

PUBLIC int sys_get (int stream, char *line, int maxlen, char *prompt)
{
    if (ext_get (stream, line, maxlen, prompt))
		return 0;
	else
    {
        line[0] = 0;
        return do_get (stream, line, maxlen, prompt, 1);
    }
}

PUBLIC int sys_edit (int stream, char *line, int maxlen, int cursor)
{
    return (do_get (stream, line, maxlen, "E ", cursor));
}

PUBLIC void *sys_alloc(long size)
{
	if (size > MAXUNSIGNED)
		return NULL;
	return calloc(1, (unsigned) size);
}

PUBLIC void *sys_realloc(void *block, long newsize)
{
	if (newsize > MAXUNSIGNED)
		return NULL;
	return realloc(block, (unsigned) newsize);
}

PUBLIC void sys_free(void *p)
{
	free(p);
}

PUBLIC void sys_chdir(char *dir)
{
	if (chdir(dir)<0)
		run_error(DIR_ERR,strerror(errno));
}

PUBLIC void sys_mkdir(char *dir)
{
	if (!mkdir(dir)<0)
		run_error(DIR_ERR,strerror(errno));
}

PUBLIC void sys_rmdir(char *dir)
{
	if (rmdir(dir)<0)
		run_error(DIR_ERR,strerror(errno));
}

PUBLIC char *sys_key (long delay)
{
    static char result[2] = {0, 0};
    int key;

    result[0] = 0;

    /* Delay < 0 indicates wait until key press. */
    if (delay < 0)
        result[0] = getkey (NULL);
    else if (delay == 0)
        result[0] = getkey (&key);
    else
    {
        clock_t tstart, tend;

        tstart = clock();
        tend = tstart + (delay * CLOCKS_PER_SEC);

        /* Repeat until 'delay' seconds have passed or key is pressed. */
        while (tstart <= tend)
        {
            if ((result[0] = getkey (&key)) != 0)
                break;
            tstart = clock();
        }
    }

    return result;
}

PUBLIC int sys_call_scan(struct id_rec *id, struct exp_list *exproot,
			 char *errtext)
{
	int rc = ext_call_scan(id, exproot, errtext);
	if (rc == -1) {
        sprintf (errtext, "PROCedure %s not found", id->name);
		return 0;
	}
	return rc;
}

PUBLIC int sys_call(struct id_rec *id, struct exp_list *exproot,
		    int calltype, void **result, enum VAL_TYPE *type)
{
	return ext_call(id, exproot, calltype, result, type);
}

PUBLIC void sys_sys_exp(struct exp_list *exproot, void **result,
			enum VAL_TYPE *type)
{
	if (ext_sys_exp(exproot, result, type) == -1)
        run_error (SYS_ERR, "Unknown SYS() command");
}

PUBLIC void sys_syss_exp(struct exp_list *exproot, struct string **result,
			 enum VAL_TYPE *type)
{
	if (ext_syss_exp(exproot, result, type) == -1)
		run_error(SYS_ERR, "Unknown SYS$() command");
}

PUBLIC int sys_sys_stat(struct exp_list *exproot)
{
	int rc = ext_sys_stat(exproot);
	if (rc == -1)
		run_error(SYS_ERR, "Unknown SYS statement command");
	return rc;
}
