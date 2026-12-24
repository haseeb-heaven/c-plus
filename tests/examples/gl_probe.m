// Capability probe for the OpenGL GUI example suites.
// Requests the same accelerated OpenGL 3.2 core context that sokol_app.h and
// raylib need, then prints one machine-readable line:
//   GL_PROBE available version=<GL_VERSION>
//   GL_PROBE unavailable reason=<why>
// Exit status 0 means an OpenGL context can be created on this host.
#define GL_SILENCE_DEPRECATION 1
#import <Cocoa/Cocoa.h>
#import <OpenGL/OpenGL.h>
#import <OpenGL/gl3.h>
#include <stdio.h>

int main(void) {
    @autoreleasepool {
        NSOpenGLPixelFormatAttribute attrs[] = {
            NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersion3_2Core,
            NSOpenGLPFAColorSize, 24,
            NSOpenGLPFAAlphaSize, 8,
            NSOpenGLPFADepthSize, 24,
            NSOpenGLPFAStencilSize, 8,
            NSOpenGLPFADoubleBuffer,
            NSOpenGLPFAAccelerated,
            0
        };
        NSOpenGLPixelFormat *format =
            [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
        if (format == nil) {
            printf("GL_PROBE unavailable reason=no-opengl-pixel-format\n");
            return 1;
        }
        NSOpenGLContext *context =
            [[NSOpenGLContext alloc] initWithFormat:format shareContext:nil];
        if (context == nil) {
            printf("GL_PROBE unavailable reason=no-opengl-context\n");
            return 1;
        }
        [context makeCurrentContext];
        const GLubyte *version = glGetString(GL_VERSION);
        if (version == NULL) {
            printf("GL_PROBE unavailable reason=no-opengl-version\n");
            return 1;
        }
        printf("GL_PROBE available version=%s\n", (const char *)version);
    }
    return 0;
}
