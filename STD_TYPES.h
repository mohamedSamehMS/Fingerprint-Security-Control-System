/*
 * STD_TYPES.h
 */

#ifndef STD_TYPES_H_
#define STD_TYPES_H_

/* Unsigned Integers */
typedef unsigned char         u8;
typedef unsigned short int    u16;
typedef unsigned long int     u32;
typedef unsigned long long    u64;

/* Signed Integers */
typedef signed char           s8;
typedef signed short int      s16;
typedef signed long int       s32;
typedef signed long long      s64;

/* Real/Floating Point Numbers */
typedef float                 f32;
typedef double                f64;

/* Boolean Values */
typedef unsigned char         boolean;

#ifndef TRUE
#define TRUE                  ((boolean) 1)
#endif

#ifndef FALSE
#define FALSE                 ((boolean) 0)
#endif

/* Standard Null Pointer Definition */
#ifndef NULL
#define NULL                  ((void *) 0)
#endif

#ifndef NULL_PTR
#define NULL_PTR              ((void *) 0)
#endif

/* Common Return Types */
typedef u8 Std_ReturnType;

#define E_OK                  ((Std_ReturnType) 0)
#define E_NOT_OK              ((Std_ReturnType) 1)

#endif /* STD_TYPES_H_ */
