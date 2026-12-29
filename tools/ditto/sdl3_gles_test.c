#include <SDL3/SDL.h>
#include <GLES3/gl3.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

typedef struct {
    bool explicit_load;
    bool gles31;
    bool late_attributes;
    bool no_depth;
    bool no_stencil;
    bool make_current;
    bool resizable;
    bool repeat_attributes;
} Options;

static void set_attributes(const Options *opts)
{
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,
                        SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,
                        opts->gles31 ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    if (opts->no_depth)
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);

    if (opts->no_stencil)
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);
}

int main(int argc, char **argv)
{
    Options opts = {0};

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--explicit-load"))
            opts.explicit_load = true;
        else if (!strcmp(argv[i], "--gles31"))
            opts.gles31 = true;
        else if (!strcmp(argv[i], "--late-attributes"))
            opts.late_attributes = true;
        else if (!strcmp(argv[i], "--no-depth"))
            opts.no_depth = true;
        else if (!strcmp(argv[i], "--no-stencil"))
            opts.no_stencil = true;
        else if (!strcmp(argv[i], "--make-current"))
            opts.make_current = true;
        else if (!strcmp(argv[i], "--resizable"))
            opts.resizable = true;
        else if (!strcmp(argv[i], "--repeat-attributes"))
            opts.repeat_attributes = true;
        else if (!strcmp(argv[i], "--all"))
            opts = (Options){
                .explicit_load = true,
                .gles31 = true,
                .late_attributes = true,
                .no_depth = true,
                .no_stencil = true,
                .make_current = true,
                .resizable = true
            };
        else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 2;
        }
    }

    SDL_Window *window = NULL;
    SDL_GLContext context = NULL;
    bool library_loaded = false;
    int result = 1;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    printf("Video driver: %s\n", SDL_GetCurrentVideoDriver());

    printf("Options: load=%d gles31=%d late=%d depth0=%d "
           "stencil0=%d current=%d resizable=%d repeat=%d\n",
           opts.explicit_load, opts.gles31,
           opts.late_attributes, opts.no_depth,
           opts.no_stencil, opts.make_current,
           opts.resizable, opts.repeat_attributes);

    if (!opts.late_attributes)
        set_attributes(&opts);

    if (opts.explicit_load) {
        if (!SDL_GL_LoadLibrary(NULL)) {
            fprintf(stderr, "LoadLibrary: %s\n", SDL_GetError());
            goto cleanup;
        }

        library_loaded = true;
    }

    SDL_WindowFlags flags =
        SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN;

    if (opts.resizable)
        flags |= SDL_WINDOW_RESIZABLE;

    window = SDL_CreateWindow(
        "Ditto SDL3 diagnostic",
        1920, 1080,
        flags
    );

    if (!window) {
        fprintf(stderr, "CreateWindow: %s\n", SDL_GetError());
        goto cleanup;
    }

    if (opts.late_attributes || opts.repeat_attributes)
        set_attributes(&opts);

    context = SDL_GL_CreateContext(window);

    if (!context) {
        fprintf(stderr, "CreateContext: %s\n", SDL_GetError());
        goto cleanup;
    }

    if (opts.make_current) {
        if (!SDL_GL_MakeCurrent(window, context)) {
            fprintf(stderr, "MakeCurrent: %s\n", SDL_GetError());
            goto cleanup;
        }
    }

    printf("GL_VENDOR: %s\n", glGetString(GL_VENDOR));
    printf("GL_RENDERER: %s\n", glGetString(GL_RENDERER));
    printf("GL_VERSION: %s\n", glGetString(GL_VERSION));

    int w, h;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    printf("Drawable: %dx%d\n", w, h);

    glViewport(0, 0, w, h);

    if (!SDL_GL_SetSwapInterval(1))
        printf("SwapInterval: %s\n", SDL_GetError());

    for (int i = 0; i < 300; i++) {
        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT)
                goto cleanup;
        }

        int color = (i / 100) % 3;

        glClearColor(
            color == 0 ? 1.0f : 0.0f,
            color == 1 ? 1.0f : 0.0f,
            color == 2 ? 1.0f : 0.0f,
            1.0f
        );

        glClear(GL_COLOR_BUFFER_BIT);

        GLenum error = glGetError();

        if (error != GL_NO_ERROR) {
            fprintf(stderr, "GL error: 0x%x\n", error);
            goto cleanup;
        }

        if (!SDL_GL_SwapWindow(window)) {
            fprintf(stderr, "Swap FAILED at frame %d: %s\n",
                    i, SDL_GetError());
            goto cleanup;
        }

        if (i % 100 == 0) {
            printf("Frame %d: swap OK\n", i);
            fflush(stdout);
        }
    }

    printf("SUCCESS\n");
    result = 0;

cleanup:
    if (context)
        SDL_GL_DestroyContext(context);

    if (window)
        SDL_DestroyWindow(window);

    if (library_loaded)
        SDL_GL_UnloadLibrary();

    SDL_Quit();
    return result;
}
