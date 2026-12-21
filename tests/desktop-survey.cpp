// Optional fast capture target. Use the desktop game frontend and GL
// driver, with the same stills harness as the headless CI renderer.
#include "benchmark.hpp"
#include "stills.hpp"
#ifdef DC_FULL_DISTRICTS
#include "district-survey.hpp"
#else
#include "district-stills.hpp"
#endif
int main(int argc,char** argv){
    if(argc<4 || std::string(argv[3])!="--survey")return 1;
    try{
        using namespace dc;
        if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
#ifdef __APPLE__
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
        auto window=SDL_CreateWindow("District survey",stillWidth,stillHeight,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!window)throw std::runtime_error(SDL_GetError());
        auto context=SDL_GL_CreateContext(window);
        if(!context)throw std::runtime_error(SDL_GetError());
        std::cout<<glGetString(GL_RENDERER)<<std::endl;
        {
            auto app=std::make_unique<App>(1986,argv[1]);
            // Settings queries the actual window size. Other groups use
            // the headless input and audio paths, including tape playback.
            if(argc>5 && string(argv[4])=="publication" && string(argv[5])=="menus")
                app->window=window;
            app->scene.init(argv[1]);
            app->ui.init(argv[1]);
#ifdef DC_FULL_DISTRICTS
            survey(*app,argc,argv);
#else
            if(argc!=5 || string(argv[4])!="materials")return 1;
            printStills(*app,argv[2]);
            growthStills(*app,argv[2]);
#endif
        }
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 0;
    } catch(const std::exception &e) {
        std::cerr<<e.what()<<"\n";
        return 2;
    }
}
