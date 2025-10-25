#include "main.h"

int main(int argc, char **argv)
{

    //default values for n and p
    //n= number of days in a year
    unsigned long n = 365;
    //p = probability that at least two people share their birthdate
    float p = 0.5f;

    unsigned short benchmarking = 0;
    unsigned short version = 0;
    size_t benchmark_iterations = 10'000'000;

    //declaration of variables needed for getopt
    errno = 0;
    char opt;
    char *err = NULL;
    //sn=new n, if conversion successful
    unsigned long sn;

    while ((opt = getopt(argc, argv, "cn:p:bi:h:v:")) != -1) {
        switch (opt) {
            //c is a hidden option to create the look up tables, should never be used, only for demonstration purposes
            case 'c':
                print_warning();
                return (create_look_up_tables() ? EXIT_FAILURE : EXIT_SUCCESS);
            case 'n':
                sn = strtoul(optarg, &err, 10);
                if (optarg == err || errno == ERANGE || errno == EINVAL || (errno != 0 && sn == 0)) {
                    fprintf(stderr, "Error: Could not convert %s to a valid unsigned integral value for n.\n",
                            optarg);
                    return print_help(argv[0], EXIT_FAILURE);
                }

                n = sn;
                break;
            case 'p':
                p = strtof(optarg, &err);
                if (optarg == err || errno == ERANGE || errno == EINVAL || (errno != 0 && n == 0)) {
                    fprintf(stderr, "Error: Could not convert %s to a valid float value for p.\n", optarg);
                    return print_help(argv[0], EXIT_FAILURE);
                } else if (p < 0 || p >= 1) {
                    fprintf(stderr, "Error: the value %f of p was not in the expected interval.\n", p);
                    return print_help(argv[0], EXIT_FAILURE);
                }
                break;
            case 'b':
                benchmarking = 1;
                break;
            case 'i':
                sn = strtol(optarg, &err, 10);
                if (optarg == err || errno == ERANGE || errno == EINVAL || (errno != 0 && sn == 0)) {
                    fprintf(stderr, "Error: Could not convert %s to a valid unsigned integral value for i.\n",
                            optarg);
                    return print_help(argv[0], EXIT_FAILURE);
                } else if (sn < 1) {
                    fprintf(stderr, "Error: the value of i has to be greater than 0 but was %ld.\n", sn);
                    return print_help(argv[0], EXIT_FAILURE);
                }
                benchmark_iterations = sn;
                benchmarking = 1;
                break;
            case 'h':
                return print_help(argv[0], EXIT_SUCCESS);
            case 'v':
                sn = strtol(optarg, &err, 10);
                if (optarg == err || errno == ERANGE || errno == EINVAL || (errno != 0 && sn == 0)) {
                    fprintf(stderr, "Error: Could not convert %s to a valid unsigned integral value for o.\n",
                            optarg);
                    return print_help(argv[0], EXIT_FAILURE);
                } else if ((unsigned long) sn > 2) {
                    fprintf(stderr, "Error: No implementation found for version with  index %ld.\n",
                            sn);
                    return print_help(argv[0], EXIT_FAILURE);
                }
                version = sn;
                break;
            default:
                return print_help(argv[0], EXIT_FAILURE);
        }
    }
    printf("params: n: %lu, p: %f", n, p);
    printf("\n\n");
    //iterations_in_function should be in [1,255]
    const unsigned short iterations_in_function = 5;
    if (benchmarking == 0) {
        switch (version) {
            case 0:
                printf("\n-------Results of birth_num_implementations------------ \n");
                print_birthday_num_results(n, p);
                break;
            case 1:
                printf("\n-------Printing sqrt implementions------------ \n");
                return print_results_other_implementations(version, iterations_in_function, n);
            case 2:
                printf("\n-------Printing ln implementions------------ \n");
                return print_results_other_implementations(version, iterations_in_function, p);
            default:
                printf("version parameter not recognized\n");
                return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
    }

    //Benchmarking
    printf("\n-------Benchmarking with %ld iterations------------ \n", benchmark_iterations);
    // the number of iterations the iterative functions should perform
    if (version == 0) {
        printf("\nbirthday_num (ASM)\n");
        benchmark_function_nf(birthday_num_asm, benchmark_iterations, n, p);

        printf("\nbirthday_num (ASM, computed with sqrtss)\n");
        benchmark_function_nf(birthday_num_asm_sqrtss, benchmark_iterations, n, p);

        printf("\nbirthday_num (C)\n");
        benchmark_function_nf(birthday_num_c, benchmark_iterations, n, p);

        printf("\nbirthday_num (C, using lookups)\n");
        benchmark_function_nf(birthday_num_c_lookup, benchmark_iterations, n, p);

        printf("\nbirthday_num (C, using lookups for log only)\n");
        benchmark_function_nf(birthday_num_c_lookup_sqrtf, benchmark_iterations, n, p);
    } else if (version == 1) {
        printf("\nNumber of iterations used for iterative functions: %d\n", iterations_in_function);
        printf("\nsqrt_asm\n");
        benchmark_function_f(sqrt_asm, benchmark_iterations, n);

        printf("\nsqrt_asm_heron\n");
        benchmark_function_fi(sqrt_asm_heron, benchmark_iterations, n, iterations_in_function);

        //we do not test for after-comma digits
        printf("\nsqrt_digit_by_digit\n");
        benchmark_function_fi(sqrt_digit_by_digit, benchmark_iterations, n, 0);
    } else if (version == 2) {
        printf("\nNumber of iterations used for iterative functions: %d\n", iterations_in_function);
        printf("\nlog_asm\n");
        benchmark_function_f(log_asm, benchmark_iterations, p);

        printf("\nlog_asm_taylor\n");
        benchmark_function_fi(log_asm_taylor, benchmark_iterations, p, iterations_in_function);

        printf("\nlog_asm_simd\n");
        benchmark_function_fi(log_asm_simd, benchmark_iterations, p, iterations_in_function);

        printf("\nlog_asm_simd_5iter\n");
        benchmark_function_f(log_asm_simd_5iter, benchmark_iterations, p);
    }

    return EXIT_SUCCESS;
}

void print_birthday_num_results(unsigned long n, float p)
{
    float ba = birthday_num_asm(n, p);
    float bas = birthday_num_asm_sqrtss(n, p);
    float bc = birthday_num_c(n, p);
    float bcl = birthday_num_c_lookup(n, p);
    float bcls = birthday_num_c_lookup_sqrtf(n, p);

    printf("%f birthday_num (ASM)\n", ba);
    printf("%f birthday_num (ASM, computed with sqrtss)\n", bas);
    printf("%f birthday_num (C)\n\n", bc);

    printf("%f birthday_num (C, using lookups)\n", bcl);
    printf("%f birthday_num (C, using lookups for log only)\n", bcls);

    printf("\n%f%% relative error between ASM and C\n", fabsf(bc - ba) / bc * 100);
    printf("%f%% relative error between ASM (with sqrtss) and C\n", fabsf(bc - bas) / bc * 100);

    printf("%f%% relative error between  C using lookups and C s"
           "(should be same as relative error between ASM and C)\n", fabsf(bc - bcl) / bc * 100);
    printf("%f%% relative error between C using lookups for log only and C "
           "(should be same as relative error between ASM (with sqrtss) and C)\n\n", fabsf(bc - bcls) / bc * 100);
}

int print_results_other_implementations(int mode, unsigned short i, float f)
{

    if (mode == 1) {
        if (f == 0) {
            printf("Please use a number n > 0 for testing the alternative sqrt implementations.\n");
            return EXIT_FAILURE;
        }
        const unsigned short digits_after_comma_digit_by_digit = 24; //max precision
        printf("\nNumber of iterations used for iterative functions: %d\n", i);
        printf("\n%f sqrt_asm\n", sqrt_asm(f));
        printf("\n%f sqrt_asm_heron\n", sqrt_asm_heron(f, i));
        printf("\n%f sqrt_digit_by_digit\n", sqrt_digit_by_digit(f, digits_after_comma_digit_by_digit));

    } else {

        printf("\nNumber of iterations used for iterative functions: %d\n", i);
        printf("\n%f log_asm\n", log_asm(1 - f));
        printf("\n%f log_asm_taylor\n", log_asm_taylor(1 - f, i));
        printf("\n%f log_asm_simd\n", log_asm_simd(1 - f, i));
        printf("\n%f log_asm_simd_5iter\n", log_asm_simd_5iter(1 - f));
    }
    return EXIT_SUCCESS;

}

float birthday_num_c(unsigned long n, float p)
{
    return (1 + sqrtf(1 - 8.0f * n * logf(1 - p))) * 0.5f;
}

float birthday_num_c_lookup_sqrtf(unsigned long n, float p)
{
    p = 1 - p;

    int exp;
    float man = split_float(p, &exp);

    //lookup the exponent and the scaled mantissa
    p = LUT_LOG_EXP[exp] + LUT_LOG_MAN[(int) roundf(((man - 1.0f) * 500.0f))];
    return (1 + sqrtf(1 - (n * 8.0f * p))) * 0.5f;
}

float birthday_num_c_lookup(unsigned long n, float p)
{
    p = 1 - p;

    int exp;
    float man = split_float(p, &exp);

    //lookup the exponent and the scaled mantissa
    p = LUT_LOG_EXP[exp] + LUT_LOG_MAN[(int) roundf(((man - 1.0f) * ((float) LUT_LOG_MAN_SIZE - 1)))];


    p = (n * 8.0f * p);
    p = 1.0f - p;
    man = split_float(p, &exp);

    //lookup the exponent and the scaled mantissa, 127= bias, table only contains values for positive exponents
    p = LUT_SQRT_EXP[exp - 127] * LUT_SQRT_MAN[(int) roundf(((man - 1.0f) * ((float) LUT_SQRT_MAN_SIZE - 1)))];


    return (1 + p) * 0.5f;
}

float split_float(float x, int *exp)
{
    //define union to represent a float as an int for shifting without errors
    typedef union
    {
        unsigned int i;
        float f;
    } u;
    u u1;
    u1.f = x;
    //extract the exponent
    *exp = u1.i >> 23;
    //set the exponent to 127 (= 0) to get the mantissa
    u1.i = (u1.i & 0x7fffff) | 0x3f800000;
    return u1.f;
}

void benchmark_function_nf(float (*func)(unsigned long, float), size_t benchmark_iterations, unsigned long n, float p)
{
    double start = current_time();
    for (size_t i = 0; i < benchmark_iterations; i++) {
        func(n, p);
    }
    double end = current_time();

    printf("%.16f seconds (total of %ld calls)\n", end - start, benchmark_iterations);
    sleep(1);
}

void benchmark_function_f(float (*func)(float), size_t benchmark_iterations, float f)
{
    double start = current_time();
    for (size_t i = 0; i < benchmark_iterations; i++) {
        func(f);
    }
    double end = current_time();

    printf("%.16f seconds (total of %ld calls) \n", end - start, benchmark_iterations);
    sleep(1);
}

void benchmark_function_fi(float (*func)(float, unsigned int), size_t benchmark_iterations, float f, unsigned int it)
{
    double start = current_time();
    for (size_t i = 0; i < benchmark_iterations; i++) {
        func(f, it);
    }
    double end = current_time();

    printf("%.16f seconds (total of %ld calls) \n", end - start, benchmark_iterations);
    sleep(1);
}

static inline double current_time()
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

int print_help(char *prog_name, int error)
{
    fprintf((error == 0 ? stdout : stderr),
            "Usage: %s -n <days> -p <probability> -b -i <iterations> -v <version>\n"
            "-n days                    (0 <= n)                                 default: 365\n"
            "-p probability             (0 <= p < 1)                             default: 0.5\n"
            "-b benchmarking                                                     default: benchmarking disabled\n"
            "   -b enables benchmarking \n"
            "   if no -v parameter is used, the birthday_num implementations will be benchmarked\n"
            "   otherwise, the functions selected with the -v parameter will be benchmarked\n"
            "   if disabled & no -v parameter used, the birthday problem formula will simply be calculated instead\n"
            "-i iterations              (i >= 1)                                 default: 10000000 iterations\n"
            "   number of iterations used in benchmarking\n"
            "-v version   (0 <= o <= 2)                                          default: 0 \n"
            "   selects, which implementation versions should be printed\n"
            "   possible versions:\n"
            "   (0 = prints out the results of the birthday_num implementations (using n as days, p as probability))\n"
            "   (1 = prints out the results of the sqrt implementations (calculating sqrt of n))\n"
            "   (2 = prints out the results of the ln implementations (calculating ln of 1-p)\n"
            "-h print help\n",
            prog_name);
    return error;
}

int print_to_file(int n_max, float p_max, float steps)
{
    FILE *f;
    f = fopen("val.csv", "w");
    if (f == NULL)
        return -1;
    for (int i = 1; i < n_max; i++) {
        for (float j = steps; j < p_max; j += steps) {
            fprintf(f, "\"%d:%f:%f:%f\",", i, j, birthday_num_asm(i, j), birthday_num_c(i, j));
        }
    }
    fclose(f);

    f = fopen("val.csv", "r+");
    char current_char = 0;
    char to_replace = '.';
    char replacement = ',';
    while ((current_char = fgetc(f)) != EOF) {
        if (current_char == to_replace) {
            fseek(f, ftell(f) - 1, SEEK_SET);
            fprintf(f, "%c", replacement);
        }
    }
    fclose(f);
    return 0;
}

int create_look_up_tables()
{
    FILE *f;
    f = fopen("look_up_tables.S", "w");
    if (f == NULL) {
        fprintf(stderr, "The file 'look_up_tables.S' was not found.\n");
        return -1;
    }
    fprintf(f, ".intel_syntax noprefix\n\n"
               "//The LUT tables do not have a dot in front of their names, so that we can use them in C\n"
               ".global LUT_LOG_EXP\n"
               ".global LUT_LOG_MAN\n"
               ".global LUT_SQRT_EXP\n"
               ".global LUT_SQRT_MAN\n"
               ".global LUT_SQRT_MAN_SCALE\n"
               ".global LUT_LOG_MAN_SCALE\n"
               ".section .rodata\n\n");
    fprintf(f, "LUT_SQRT_MAN_SCALE: .long 0x%08x\n"
               "LUT_LOG_MAN_SCALE: .long 0x%08x\n\n",
            get_float_hex_as_int((float) (LUT_SQRT_MAN_SIZE - 1)),
            get_float_hex_as_int((float) (LUT_LOG_MAN_SIZE - 1)));
    create_LUT_LOG_EXP(f);
    create_LUT_LOG_MAN(f);
    create_LUT_SQRT_EXP(f);
    create_LUT_SQRT_MAN(f);
    fclose(f);
    fprintf(stdout, "Successfully created all lookup tables in 'look_up_tables.S'.\n");
    return 0;
}

uint32_t get_float_hex_as_int(float f)
{
    union
    {
        float f;
        uint32_t i;
    } f2u = {.f= f};

    return f2u.i;
}

void create_LUT_LOG_EXP(FILE *f)
{
    static const int amount = LUT_LOG_EXP_SIZE;
    float result[amount];
    for (int i = 0; i < amount; i++) {
        double resultd = (i - amount + 1) * log(2);
        result[i] = (float) resultd;
    }
    write_table_to_file(f, "LUT_LOG_EXP", result, amount);
}

void create_LUT_LOG_MAN(FILE *f)
{
    static const int amount = LUT_LOG_MAN_SIZE;

    static const double scale = (double) (amount - 1);

    float result[amount];
    for (int counter = 0; counter < amount; counter++) {
        double resultd = log(1.0 + ((double) counter / scale));
        result[counter] = (float) resultd;
    }
    write_table_to_file(f, "LUT_LOG_MAN", result, amount);
}

void create_LUT_SQRT_EXP(FILE *f)
{
    static const int amount = LUT_SQRT_EXP_SIZE;
    float result[amount];
    for (int i = 0; i < amount; i++) {
        double resultd = sqrt(pow(2, i));
        result[i] = (float) resultd;
    }
    write_table_to_file(f, "LUT_SQRT_EXP", result, amount);
}

void create_LUT_SQRT_MAN(FILE *f)
{
    static const int amount = LUT_SQRT_MAN_SIZE;
    static const double scale = (double) (amount - 1);
    float result[amount];
    for (int counter = 0; counter < amount; counter++) {
        double resultd = sqrt(1.0 + (double) counter / scale);
        result[counter] = (float) resultd;
    }
    write_table_to_file(f, "LUT_SQRT_MAN", result, amount);
}

void write_table_to_file(FILE *f, char *name, float *values, int amount)
{
    fprintf(f, "%s: ", name);
    static const int numbers_per_line = 9;
    for (int i = 0; i < amount; i++) {
        if (i % numbers_per_line == 0)
            fprintf(f, "\n  .int ");
        fprintf(f, "0x%08x", *(unsigned int *) &values[i]);
        if (i != amount - 1 && i % numbers_per_line != numbers_per_line - 1)
            fprintf(f, ", ");
    }
    fprintf(f, "\n");
}

void print_warning()
{
    printf("Warning: The Lookup Tables are needed at compile time, recalculating them now will have no "
           "effect until you recompile the program.\n");
}
