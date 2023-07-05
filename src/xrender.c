#include <X11/X.h>
#include <X11/Xlib.h>

#include "bool.h"
#include <stdio.h>
#include "project.h"
#include "term.h"

#include <GL/gl.h>
#include <GL/glx.h>
#include <GL/glu.h>

Display *dpy;
Window main_window;
GLXContext gl_context;
bool fully_setup;

Atom wm_delete_message;

void blocc_xrender_gl_render()
{
	glClearColor(1.0, 1.0, 1.0, 1.0);
	glClear(GL_COLOR_BUFFER_BIT);
}

void blocc_xrender_loop(Project* project)
{
	if (!fully_setup)
	{
		perror("blocc_xrender_setup not setup, maybe from an error");
		return;
	}

	XEvent xevent;

	for(;;)
	{
		bool leavewindow = FALSE;

		while (XPending(dpy))
		{
			XNextEvent(dpy, &xevent);

			switch(xevent.type)
			{
				case LeaveNotify:
				{
					printf("leave!\n");
					leavewindow = TRUE;
					break;
				}
				case Expose:
				{
					XWindowAttributes gwa;
					XGetWindowAttributes(dpy, main_window, &gwa);
					glViewport(0, 0, gwa.width, gwa.height);
					blocc_xrender_gl_render();
					glXSwapBuffers(dpy, main_window);

					break;
				}
				case ClientMessage:
				{
					if (xevent.xclient.data.l[0] == wm_delete_message)
					{
						leavewindow = TRUE;
					}
					break;
				}
				default:
					break;
			}

		}

		blocc_project_run_tick(project);

		if (leavewindow)
		{
			break;
		}
	}
}

void blocc_xrender_safely_exit()
{
	glXMakeCurrent(dpy, None, NULL);
	glXDestroyContext(dpy, gl_context);
	XDestroyWindow(dpy, main_window);
	XCloseDisplay(dpy);
}

int blocc_xrender_setup()
{
	// i forgot that wayland exists
	dpy = XOpenDisplay(NULL);

	if (dpy == NULL)
	{
		perror(TERM_ERROR("cannot connect to X11 display"));
		return 1;
	}

	Window root_win = DefaultRootWindow(dpy);

	GLuint att[] = {GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_DOUBLEBUFFER, None};

	XVisualInfo* vinfo = glXChooseVisual(dpy, 0, att);

	if (vinfo == NULL)
	{
		perror(TERM_ERROR("no visual found for opengl"));
		return 1;
	}
	else {
		printf("visual info - %p\n", (void*)vinfo);
	}

	Colormap colormap = XCreateColormap(dpy, root_win, vinfo->visual, AllocNone);

	XSetWindowAttributes swa = {.colormap=colormap, .event_mask=ExposureMask | KeyPressMask};
		
	main_window = XCreateWindow(dpy, root_win, 0, 0, 480, 360, 0, vinfo->depth, InputOutput, vinfo->visual, CWColormap | CWEventMask, &swa);

	XMapWindow(dpy, main_window);
	XStoreName(dpy, main_window, "blocc - project");

	gl_context = glXCreateContext(dpy, vinfo, NULL, GL_TRUE);
	glXMakeCurrent(dpy, main_window, gl_context);


	wm_delete_message = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
	XSetWMProtocols(dpy, main_window, &wm_delete_message, 1);

	fully_setup = TRUE;

	return 0;
}
