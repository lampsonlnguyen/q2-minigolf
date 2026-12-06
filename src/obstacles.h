#ifndef GOLF_OBSTACLES_H
#define GOLF_OBSTACLES_H
#include "original.h"
#include "game.h"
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
#define COURSE_SCENE_LIMIT 256u
/* Provisional 60 Hz presentation clock; the original clock unit is unknown. */
#define COURSE_ANIMATION_HZ 60u
typedef struct { int32_t corners[8], x, y; int16_t rotation; uint16_t animation; uint32_t flags; } CoursePlacement;
typedef struct { unsigned count; CoursePlacement items[COURSE_SCENE_LIMIT]; } CoursePlacements;
/* Transform placement-local artwork coordinates to course geometry coordinates.
 * This is a spatial mapping only, not a declaration of solidity. */
int course_placement_point(const CoursePlacement *p,const CourseHole *h,double x,double y,double *gx,double *gy);
/* Explicit per-frame solid segments in placement-local coordinates.
 * No sprite is implicitly solid. Caller owns the descriptors. */
typedef struct { unsigned placement, frame; double ax,ay,bx,by; } CourseSolid;
typedef struct { const CourseArt *art; const CoursePlacements *placements; const CourseHole *hole; const CourseSolid *solids; unsigned count; } CourseBarrierScene;
int course_barrier_provider(void *context,unsigned index,double time,GolfBarrier *out);
/* Tiki windmills: the only animated placements given collision. The four
 * sails are rotating segments. Blade phase and the 22.5 degree per frame
 * rate are measured from the original four-frame sail artwork; the
 * original engine's exact sail collision shape is not recoverable. */
#define COURSE_WINDMILL_LIMIT 4u
#define COURSE_WINDMILL_BLADES 4u
#define COURSE_WINDMILL_INNER 5.0
#define COURSE_WINDMILL_OUTER 42.0
typedef struct { double x,y,phase; } CourseWindmill;
typedef struct { unsigned count; CourseWindmill items[COURSE_WINDMILL_LIMIT]; } CourseWindmills;
/* Sail angle (radians, y-down local frame) at simulation time in seconds. */
double course_windmill_angle(double time);
int course_windmills(CourseWindmills *out,const CourseArt *a,const CoursePlacements *p,const CourseHole *h);
/* GolfBarrierProvider over a CourseWindmills context; index = mill*4+blade. */
int course_windmill_provider(void *context,unsigned index,double time,GolfBarrier *out);
int course_placements(CoursePlacements *out,const CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole);
/* Build a deduplicated world scene preserving all observed per-hole order constraints. */
int course_world_scene(CoursePlacements *out,const CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in);
/* Select original frame using the recorded hold field and a provisional clock.
 * Static and unverified one-shot types remain on the first frame. */
unsigned course_timed_step(const CourseAnimation *a,uint32_t tick);
int course_scene_changed(const CourseArt *a,const CoursePlacements *p,uint32_t old_tick,uint32_t tick);
int course_scene_timed(const CourseArt *a,const CoursePlacements *p,const CourseHole *h,uint32_t tick,uint16_t *frame);
/* Explicit sequence step, modulo each sequence length, for inspection only. */
int course_scene(const CourseArt *a,const CoursePlacements *p,const CourseHole *h,unsigned step,uint16_t *frame);
/* Caller retains the data and sheet blobs for the lifetime of CourseArt. */
int course_art(CourseArt *a,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,const uint8_t *s,size_t sn,const uint8_t *si,size_t sin);
/* Validate geometry references to nonempty slots, return their bitmask. */
int course_linked_slots(const CourseHole *h,const CourseObjects *o,uint16_t *mask);
int course_objects(CourseObjects *o,const uint8_t *d,size_t dn,const uint8_t *ix,size_t in,unsigned hole,size_t tail_offset);
/* Explicit frame index; does not guess timing or loop/trigger behavior. */
int course_animation_frame(const CourseArt *a,unsigned animation,unsigned step,unsigned *sprite);
/* Draw the trimmed sprite at the logical canvas origin. Empty frames are valid no-ops. */
int course_sprite_draw(const CourseArt *a,unsigned sprite,uint16_t *frame,unsigned width,unsigned height,int x,int y);
#endif
