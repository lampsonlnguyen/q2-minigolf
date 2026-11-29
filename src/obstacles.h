#ifndef GOLF_OBSTACLES_H
#define GOLF_OBSTACLES_H
#include "original.h"
#define COURSE_SPRITE_LIMIT 512u
#define COURSE_ANIM_LIMIT 64u
#define COURSE_ANIM_FRAMES 32u
#define COURSE_OBJECT_LIMIT 64u
/* Metadata words are intentionally unnamed until their semantics are verified. */
typedef struct { int32_t metadata[4]; unsigned count; uint16_t frames[COURSE_ANIM_FRAMES]; } CourseAnimation;
typedef struct {
    OriginalImage sheets[3]; unsigned sheet_count, sprite_count, animation_count;
    OriginalSprite sprites[COURSE_SPRITE_LIMIT];
    CourseAnimation animations[COURSE_ANIM_LIMIT];
} CourseArt;
typedef struct { int16_t x,y; uint16_t kind, flags; } CourseObject;
typedef struct { int16_t x,y; uint32_t unknown[3]; } CourseObjectSlot;
typedef struct { unsigned count; CourseObject objects[COURSE_OBJECT_LIMIT]; CourseObjectSlot slots[16]; uint32_t trailer[2]; } CourseObjects;
#define COURSE_PLACEMENT_LIMIT 64u
typedef struct { int32_t corners[8], x, y; int16_t rotation; uint16_t animation; uint32_t flags; } CoursePlacement;
typedef struct { unsigned count; CoursePlacement items[COURSE_PLACEMENT_LIMIT]; } CoursePlacements;
int course_placements(CoursePlacements *out,const CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole);
/* Explicit sequence step, modulo each sequence length, for inspection only. */
int course_scene(const CourseArt *a,const CoursePlacements *p,const CourseHole *h,unsigned step,uint16_t *frame);
/* Caller retains the data and sheet blobs for the lifetime of CourseArt. */
int course_art(CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const uint8_t *s,size_t sn,const uint8_t *si,size_t sin);
int course_objects(CourseObjects *o,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole,size_t tail_offset);
/* Explicit frame index; does not guess timing or loop/trigger behavior. */
int course_animation_frame(const CourseArt *a,unsigned animation,unsigned step,unsigned *sprite);
/* Draw the trimmed sprite at the logical canvas origin. Empty frames are valid no-ops. */
int course_sprite_draw(const CourseArt *a,unsigned sprite,uint16_t *frame,unsigned width,unsigned height,int x,int y);
#endif
