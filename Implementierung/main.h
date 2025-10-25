#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>
#include <time.h>
#include <inttypes.h>
#include <stdbool.h>
#include <string.h>

/**
 * The definition of the lookup tables
 * global variables to define the size of them are very useful here, even though it is recommended to avoid them
 */
#define LUT_LOG_EXP_SIZE 128
#define LUT_LOG_MAN_SIZE 501
#define LUT_SQRT_EXP_SIZE 129
#define LUT_SQRT_MAN_SIZE 501

extern float LUT_LOG_EXP[LUT_LOG_EXP_SIZE];
extern float LUT_LOG_MAN[LUT_LOG_MAN_SIZE];
extern float LUT_SQRT_EXP[LUT_SQRT_EXP_SIZE];
extern float LUT_SQRT_MAN[LUT_SQRT_MAN_SIZE];

extern float birthday_num_asm(unsigned long n, float p);

extern float birthday_num_asm_sqrtss(unsigned long n, float p);

extern float sqrt_asm(float f);

extern float sqrt_asm_heron(float f, unsigned int i);

extern float log_asm_taylor(float f, unsigned int i);

extern float log_asm(float f);


extern float log_asm_simd(float f, unsigned int i);

extern float log_asm_simd_5iter(float f);

extern float sqrt_digit_by_digit(float number, unsigned int digits_after_comma_binary);

/** Calculates the birthday problem using C functions from math.h.
 *  @param n :the number of days n
 *  @param p :the probability p 
 *  @return k, the people needed for the given probability p and days n*/
float birthday_num_c(unsigned long n, float p);

/** Calculates the birthday problem using lookup tables for both log and sqrt.
 *  This function uses the same techniques as its assembler equivalent birtdaynum_asm.
 *  @param n :the number of days n
 *  @param p :the probability p 
 *  @return k, the people needed for the given probability p and days n*/
float birthday_num_c_lookup(unsigned long n, float p);

/** Calculates the birthday problem using lookup tables for log and sqrtf from math.h which compiles to sqrtss.
 *   This function uses the same techniques as its assembler equivalent birtdaynum_asm_sqrt.
 *  @param n :the number of days n
 *  @param p :the probability p 
 *  @return k, the people needed for the given probability p and days n*/
float birthday_num_c_lookup_sqrtf(unsigned long n, float p);

/** Benchmarks a function with the signature float name(unsigned long, float)
 *  @param func :the function to be benchmarked 
 *  @param benchmark_iterations :the amount of benchmarking iterations 
 *  @param n :the first parameter of the function 
 *  @param p :the second parameter of the function*/
void benchmark_function_nf(float (*func)(unsigned long, float), size_t benchmark_iterations, unsigned long n, float p);

/** Benchmarks a function with the signature float name(float)
 *  @param func :the function to be benchmarked 
 *  @param benchmark_iterations :the amount of benchmarking iterations 
 *  @param f :the parameter of the function*/
void benchmark_function_f(float (*func)(float), size_t benchmark_iterations, float f);

/** Benchmarks a function with the signature float name(float, unsigned int)
 *  @param func :the function to be benchmarked 
 *  @param benchmark_iterations :the amount of benchmarking iterations 
 *  @param f :the first parameter of the function 
 *  @param i :the second parameter of the function*/
void benchmark_function_fi(float (*func)(float, unsigned int), size_t benchmark_iterations, float f, unsigned int i);

/** returns current time */
static inline double current_time();

/** Splits a float into its exponent and mantissa.
 *  @param x :the float to be split
 *  @param exp :a pointer that is filled with the exponent
 *  @return :the mantissa */
float split_float(float x, int *exp);

/** prints help
 *  @param prog_name :the name of the program 
 *  @param error : 0, if -h was used when calling the program, 1 otherwise
 *  @return 0, if -h was used when calling the program, 1 otherwise*/
int print_help(char *progName, int error);

/**
 * prints the results of the two functions birthday_num_asm and birthday_num_c for all parameter values for n from 1
 * to n_max (exclusive) and p  from steps to p_max (exclusive) to a file called values.csv
 * @param n_max maximal value for n
 * @param p_max maximal value for p
 * @param steps the step_size that p increases by per iteration
 * @return 0, when successful, -1 otherwise
 */
int print_to_file(int n_max, float p_max, float steps);

/**
 * calculates the lookup tables needed for our birthday_num_implementation and stores them in look_up_tables.S
 * @return 0, when successful, -1 otherwise
 */
int create_look_up_tables();

/**
 * creates the lookup table LUT_LOG_EXP and stores it to a file f
 * @param f the file to write to
 */
void create_LUT_LOG_EXP(FILE *f);

/**
 * creates the lookup table LUT_LOG_MAN and stores it to a file f
 * @param f the file to write to
 */
void create_LUT_LOG_MAN(FILE *f);

/**
 * creates the lookup table LUT_SQRT_EXP and stores it to a file f
 * @param f the file to write to
 */
void create_LUT_SQRT_EXP(FILE *f);

/**
 * creates the lookup table LUT_SQRT_MAN and stores it to a file f
 * @param f the file to write to
 */
void create_LUT_SQRT_MAN(FILE *f);

/**
 * writes a lookup table, that is stored in an array, to the given file
 * @param f the file to write to
 * @param name the file of the lookup table
 * @param values the values of the lookup table
 * @param amount the number of values
 */
void write_table_to_file(FILE *f, char *name, float *values, int amount);

/**
 * prints a warning regarding the calculation of the lookup tables
 */
void print_warning();

/**
 * unions a given float with an unsigned integer and returns the integer
 * @param f the float that should be represented as an int
 * @return the number f but stored in an uint32_t
 */
uint32_t get_float_hex_as_int(float f);

/**
 * prints the results of the alternative implementations for ln / sqrtss
 * @param mode whether sqrt or ln should be printed: 1 for sqrt, 2 for ln
 * @param i iterations for iterative functions
 * @param f the value to calculate root / ln for
 * @return EXIT_SUCCESS (=0) if printing was successful, EXIT_FAILURE (=1) otherwise
 */
int print_results_other_implementations(int mode, unsigned short i, float f);

/**
 * prints the results of the various birthday num implementations
 * @param n days
 * @param p probability
 */
void print_birthday_num_results(unsigned long n, float p);