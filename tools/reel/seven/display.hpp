#pragma once
#include <cairo.h>
#include "block.hpp"
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace seven {
inline void outline(cairo_t *pen,const char *s){
    auto point=[&] {
        char *after=nullptr;
        double x=std::strtod(s,&after);
        if(after==s)throw std::runtime_error("Damaged punch");
        s=after;
        return x;
    };
    while(*s){
        char command=*s++;
        if(command=='Z'){cairo_close_path(pen);continue;}
        double x=point(),y=point();
        if(command=='M')cairo_move_to(pen,x,y);
        else if(command=='L')cairo_line_to(pen,x,y);
        else if(command=='C'){
            double a=point(),b=point(),u=point(),v=point();
            cairo_curve_to(pen,x,y,a,b,u,v);
        } else throw std::runtime_error("Unknown letter command");
    }
}

inline void word(cairo_t *p,std::string text,double x,double y,double width,double height,double gap=7.25){
    double total=-gap;
    for(char c:text)total+=block(c).width+gap;
    cairo_save(p);
    cairo_translate(p,x-width/2,y-height/2);
    cairo_scale(p,width/total,height/100.);
    for(char c:text){
        Glyph g=block(c);
        outline(p,g.strokes);
        cairo_translate(p,g.width+gap,0);
    }
    cairo_restore(p);
}

// The smaller line is painted with a broad sign brush. It leans
// independently of the cut vinyl capitals below.
inline Glyph brush(char c){
    switch(c){
    case 'A':return {84,"M-4 99L7 72L2 66L14 61L48 0L68-5L82 101L58 95L55 74L27 78L17 97ZM35 59L53 57L50 27Z"};
    case 'D':return {78,"M-4 98L5 56L1 51L8 42L12 18L3 12L7 2C38-9 83-4 76 38C71 75 40 99 11 102ZM21 76C44 68 56 45 54 27C52 19 41 15 31 18Z"};
    case 'E':return {69,"M-2 93L4 61L-3 55L5 43L7 20L-2 11L70-7L68 10L29 21L25 42L60 34L58 51L22 61L20 80L68 70L61 90L3 105Z"};
    case 'F':return {66,"M-2 99L4 64L-3 57L7 46L9 22L-1 11L70-7L65 12L29 21L26 44L61 35L58 53L22 64L17 104Z"};
    case 'G':return {77,"M61 26C48 4 21 40 20 70C19 97 49 73 54 55L28 61L37 43L85 34L76 58L69 103L50 86C30 111-7 109 0 66C5 33 44-20 68 1L78 14Z"};
    case 'H':return {78,"M-4 95L6 54L0 50L8 40L14 1L34 5L27 44L54 37L63-3L82 1L65 103L44 99L51 55L25 63L16 104Z"};
    case 'I':return {28,"M-3 97L10-2L30 7L14 105Z"};
    case 'K':return {77,"M-3 101L10 4L30-4L24 41L73-7L86 11L39 53L78 99L53 99L21 66L15 104Z"};
    case 'L':return {65,"M-2 95L15-3L34 2L19 79L68 64L66 87L4 105Z"};
    case 'M':return {101,"M-4 96L16 6L38-1L47 57L78-4L101 1L90 102L72 97L78 36L47 93L31 87L26 40L13 107Z"};
    case 'N':return {80,"M-2 99L12 5L29-3L50 57L63-7L80-1L63 102L47 97L25 42L16 105Z"};
    case 'O':return {73,"M42 3C66-7 78 8 73 37C69 74 44 107 19 102C-16 95-1 25 32-1ZM52 20C42 10 6 76 24 82C37 86 62 31 52 20Z"};
    case 'R':return {74,"M-5 12C25 0 70-13 72 13C74 33 56 48 37 56L77 94L54 103L21 65L13 103L-3 97L9 25ZM28 20L23 45C43 37 56 24 50 19C46 15 37 16 28 20Z"};
    case 'S':return {68,"M65 19C47 9 18 26 21 36C24 45 72 26 66 59C62 87 17 111-3 96L4 77C16 88 48 68 45 61C42 52-2 69 0 39C3 12 43-9 66 0Z"};
    case 'T':return {79,"M0 8L85-4L78 13L51 19L35 105L14 98L28 21L-5 29Z"};
    case 'Y':return {81,"M0 1L24-5L37 36L72-4L88 6L45 57L36 104L14 96L25 54Z"};
    default:throw std::runtime_error(std::string("Missing brush stroke ")+c);
    }
}
inline void sign(cairo_t *p,const char *line,float x,float y,float width,float height){
    float advance=-4;
    for(auto s=line;*s;s++)advance+=brush(*s).width+4;
    cairo_save(p);cairo_translate(p,x-width/2,y-height/2);
    cairo_scale(p,width/advance,height/100.f);
    cairo_matrix_t lean{1,0,-.117,1,6,0};
    cairo_transform(p,&lean);
    for(int i=0;line[i];i++){
        Glyph g=brush(line[i]);
        cairo_save(p);
        cairo_translate(p,0,3*std::sin(i*2.36f));
        cairo_rotate(p,.028f*std::sin(1.17f*i+.3f));
        outline(p,g.strokes);
        cairo_restore(p);
        cairo_translate(p,g.width+4,0);
    }
    cairo_restore(p);
}
} // namespace seven
