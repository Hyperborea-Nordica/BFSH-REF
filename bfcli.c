/*
 * BlowFish CLI - Windows Command Line Utility for Blowfish Encryption
 * Based on Bruce Schneier's Blowfish implementation
 * 
 * Утилита командной строки для шифрования/дешифрования файлов с помощью Blowfish
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "blowfish.h"

#define VERSION "1.0"
#define MAX_KEY_SIZE 72
#define MAX_PASSWORD_SIZE 256
#define BUFFER_SIZE 8192

/* Режимы шифрования */
typedef enum {
    MODE_ECB,
    MODE_CBC,
    MODE_CFB,
    MODE_OFB
} CipherMode;

/* Операция */
typedef enum {
    OP_ENCRYPT,
    OP_DECRYPT
} Operation;

/* Конфигурация */
typedef struct {
    Operation operation;
    CipherMode mode;
    char *input_file;
    char *output_file;
    char *key_string;
    char *iv_string;
    int key_len;
    unsigned char key[MAX_KEY_SIZE];
    unsigned char iv[BF_BLOCK];
    int verbose;
} Config;

/* Прототипы функций */
void print_usage(const char *prog_name);
void print_version(void);
int parse_arguments(int argc, char *argv[], Config *config);
int hex_to_bytes(const char *hex, unsigned char *bytes, int max_len);
void generate_random_iv(unsigned char *iv);
int process_file(Config *config);
void print_hex(const unsigned char *data, int len);
int encrypt_file_ecb(FILE *in, FILE *out, BF_KEY *key);
int decrypt_file_ecb(FILE *in, FILE *out, BF_KEY *key);
int encrypt_file_cbc(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv);
int decrypt_file_cbc(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv);
int encrypt_file_cfb(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv);
int decrypt_file_cfb(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv);
int encrypt_file_ofb(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv);

void print_usage(const char *prog_name) {
    printf("BlowFish CLI v%s - Утилита шифрования Blowfish\n\n", VERSION);
    printf("Использование:\n");
    printf("  %s [опции] -i <входной_файл> -o <выходной_файл>\n\n", prog_name);
    printf("Опции:\n");
    printf("  -e              Шифрование (по умолчанию)\n");
    printf("  -d              Дешифрование\n");
    printf("  -i <файл>       Входной файл\n");
    printf("  -o <файл>       Выходной файл\n");
    printf("  -k <ключ>       Ключ шифрования (hex или текст)\n");
    printf("  -p <пароль>     Пароль (будет преобразован в ключ)\n");
    printf("  -v <IV>         Вектор инициализации (hex, 16 символов)\n");
    printf("  -m <режим>      Режим: ecb, cbc, cfb, ofb (по умолчанию: cbc)\n");
    printf("  -r              Генерировать случайный IV\n");
    printf("  -V              Verbose режим\n");
    printf("  -h              Показать эту справку\n");
    printf("  --version       Показать версию\n\n");
    printf("Примеры:\n");
    printf("  Шифрование файла с паролем:\n");
    printf("    %s -e -i file.txt -o file.enc -p MySecretPassword\n\n", prog_name);
    printf("  Дешифрование с hex ключом:\n");
    printf("    %s -d -i file.enc -o file.txt -k 0123456789ABCDEF\n\n", prog_name);
    printf("  Шифрование в режиме CBC со случайным IV:\n");
    printf("    %s -e -i file.txt -o file.enc -p password -m cbc -r\n\n", prog_name);
}

void print_version(void) {
    printf("BlowFish CLI v%s\n", VERSION);
    printf("Based on Bruce Schneier's Blowfish implementation\n");
    printf("Library by Eric Young (eay@cryptsoft.com)\n");
}

int hex_to_bytes(const char *hex, unsigned char *bytes, int max_len) {
    int len = strlen(hex);
    if (len % 2 != 0) return -1;
    
    int byte_len = len / 2;
    if (byte_len > max_len) byte_len = max_len;
    
    for (int i = 0; i < byte_len; i++) {
        unsigned int byte;
        if (sscanf(hex + 2*i, "%2x", &byte) != 1) {
            return -1;
        }
        bytes[i] = (unsigned char)byte;
    }
    return byte_len;
}

void generate_random_iv(unsigned char *iv) {
    srand((unsigned int)time(NULL));
    for (int i = 0; i < BF_BLOCK; i++) {
        iv[i] = (unsigned char)(rand() % 256);
    }
}

void print_hex(const unsigned char *data, int len) {
    for (int i = 0; i < len; i++) {
        printf("%02X", data[i]);
    }
    printf("\n");
}

/* Простое хеширование пароля в ключ */
void password_to_key(const char *password, unsigned char *key, int *key_len) {
    int pwd_len = strlen(password);
    int len = (pwd_len < MAX_KEY_SIZE) ? pwd_len : MAX_KEY_SIZE;
    
    /* Используем простое повторение и XOR для создания ключа */
    for (int i = 0; i < len; i++) {
        key[i] = password[i % pwd_len] ^ (i & 0xFF);
    }
    
    /* Рекомендуемая длина ключа 16 байт */
    *key_len = (len < 16) ? len : 16;
}

int parse_arguments(int argc, char *argv[], Config *config) {
    /* Инициализация по умолчанию */
    memset(config, 0, sizeof(Config));
    config->operation = OP_ENCRYPT;
    config->mode = MODE_CBC;
    config->key_len = 0;
    config->verbose = 0;
    
    int generate_iv = 0;
    char *password = NULL;
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return -1;
        } else if (strcmp(argv[i], "--version") == 0) {
            print_version();
            return -1;
        } else if (strcmp(argv[i], "-e") == 0) {
            config->operation = OP_ENCRYPT;
        } else if (strcmp(argv[i], "-d") == 0) {
            config->operation = OP_DECRYPT;
        } else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
            config->input_file = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            config->output_file = argv[++i];
        } else if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) {
            config->key_string = argv[++i];
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            password = argv[++i];
        } else if (strcmp(argv[i], "-v") == 0 && i + 1 < argc) {
            config->iv_string = argv[++i];
        } else if (strcmp(argv[i], "-m") == 0 && i + 1 < argc) {
            char *mode = argv[++i];
            if (strcmp(mode, "ecb") == 0) config->mode = MODE_ECB;
            else if (strcmp(mode, "cbc") == 0) config->mode = MODE_CBC;
            else if (strcmp(mode, "cfb") == 0) config->mode = MODE_CFB;
            else if (strcmp(mode, "ofb") == 0) config->mode = MODE_OFB;
            else {
                fprintf(stderr, "Ошибка: Неизвестный режим '%s'\n", mode);
                return -1;
            }
        } else if (strcmp(argv[i], "-r") == 0) {
            generate_iv = 1;
        } else if (strcmp(argv[i], "-V") == 0) {
            config->verbose = 1;
        }
    }
    
    /* Проверка обязательных параметров */
    if (!config->input_file || !config->output_file) {
        fprintf(stderr, "Ошибка: Необходимо указать входной и выходной файлы\n");
        print_usage(argv[0]);
        return -1;
    }
    
    /* Обработка ключа */
    if (password) {
        password_to_key(password, config->key, &config->key_len);
    } else if (config->key_string) {
        /* Попробовать как hex */
        int len = hex_to_bytes(config->key_string, config->key, MAX_KEY_SIZE);
        if (len > 0) {
            config->key_len = len;
        } else {
            /* Использовать как текст */
            int str_len = strlen(config->key_string);
            config->key_len = (str_len < MAX_KEY_SIZE) ? str_len : MAX_KEY_SIZE;
            memcpy(config->key, config->key_string, config->key_len);
        }
    } else {
        fprintf(stderr, "Ошибка: Необходимо указать ключ (-k) или пароль (-p)\n");
        return -1;
    }
    
    /* Обработка IV для режимов, которым он нужен */
    if (config->mode != MODE_ECB) {
        if (generate_iv) {
            generate_random_iv(config->iv);
            if (config->verbose) {
                printf("Сгенерирован IV: ");
                print_hex(config->iv, BF_BLOCK);
            }
        } else if (config->iv_string) {
            if (hex_to_bytes(config->iv_string, config->iv, BF_BLOCK) != BF_BLOCK) {
                fprintf(stderr, "Ошибка: IV должен быть 16 hex символов (8 байт)\n");
                return -1;
            }
        } else {
            /* IV по умолчанию (нули) */
            memset(config->iv, 0, BF_BLOCK);
            if (config->verbose) {
                printf("Используется нулевой IV\n");
            }
        }
    }
    
    return 0;
}

int encrypt_file_ecb(FILE *in, FILE *out, BF_KEY *key) {
    unsigned char inbuf[BF_BLOCK];
    unsigned char outbuf[BF_BLOCK];
    size_t bytes_read;
    
    while ((bytes_read = fread(inbuf, 1, BF_BLOCK, in)) > 0) {
        /* PKCS7 padding для последнего блока */
        if (bytes_read < BF_BLOCK) {
            unsigned char pad = BF_BLOCK - bytes_read;
            memset(inbuf + bytes_read, pad, pad);
        }
        
        BF_ecb_encrypt(inbuf, outbuf, key, BF_ENCRYPT);
        fwrite(outbuf, 1, BF_BLOCK, out);
        
        if (bytes_read < BF_BLOCK) break;
    }
    
    return 0;
}

int decrypt_file_ecb(FILE *in, FILE *out, BF_KEY *key) {
    unsigned char inbuf[BF_BLOCK];
    unsigned char outbuf[BF_BLOCK];
    unsigned char prev_block[BF_BLOCK];
    size_t bytes_read;
    int has_prev = 0;
    
    while ((bytes_read = fread(inbuf, 1, BF_BLOCK, in)) == BF_BLOCK) {
        BF_ecb_encrypt(inbuf, outbuf, key, BF_DECRYPT);
        
        if (has_prev) {
            fwrite(prev_block, 1, BF_BLOCK, out);
        }
        
        memcpy(prev_block, outbuf, BF_BLOCK);
        has_prev = 1;
    }
    
    /* Обработка последнего блока с удалением padding */
    if (has_prev) {
        unsigned char pad = prev_block[BF_BLOCK - 1];
        if (pad > 0 && pad <= BF_BLOCK) {
            fwrite(prev_block, 1, BF_BLOCK - pad, out);
        } else {
            fwrite(prev_block, 1, BF_BLOCK, out);
        }
    }
    
    return 0;
}

int encrypt_file_cbc(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv) {
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;
    unsigned char local_iv[BF_BLOCK];
    
    memcpy(local_iv, iv, BF_BLOCK);
    
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
        /* Дополнение последнего блока */
        if (bytes_read % BF_BLOCK != 0 || feof(in)) {
            unsigned char pad = BF_BLOCK - (bytes_read % BF_BLOCK);
            if (pad == BF_BLOCK && bytes_read == BUFFER_SIZE) {
                /* Полный блок, ничего не делаем */
            } else {
                memset(buffer + bytes_read, pad, pad);
                bytes_read += pad;
            }
        }
        
        BF_cbc_encrypt(buffer, buffer, bytes_read, key, local_iv, BF_ENCRYPT);
        fwrite(buffer, 1, bytes_read, out);
        
        if (feof(in)) break;
    }
    
    return 0;
}

int decrypt_file_cbc(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv) {
    unsigned char buffer[BUFFER_SIZE];
    unsigned char prev_buffer[BUFFER_SIZE];
    size_t bytes_read, prev_bytes = 0;
    unsigned char local_iv[BF_BLOCK];
    
    memcpy(local_iv, iv, BF_BLOCK);
    
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
        if (prev_bytes > 0) {
            BF_cbc_encrypt(prev_buffer, prev_buffer, prev_bytes, key, local_iv, BF_DECRYPT);
            fwrite(prev_buffer, 1, prev_bytes, out);
        }
        
        memcpy(prev_buffer, buffer, bytes_read);
        prev_bytes = bytes_read;
    }
    
    /* Обработка последнего блока с удалением padding */
    if (prev_bytes > 0) {
        BF_cbc_encrypt(prev_buffer, prev_buffer, prev_bytes, key, local_iv, BF_DECRYPT);
        
        unsigned char pad = prev_buffer[prev_bytes - 1];
        if (pad > 0 && pad <= BF_BLOCK && prev_bytes >= pad) {
            fwrite(prev_buffer, 1, prev_bytes - pad, out);
        } else {
            fwrite(prev_buffer, 1, prev_bytes, out);
        }
    }
    
    return 0;
}

int encrypt_file_cfb(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv) {
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;
    unsigned char local_iv[BF_BLOCK];
    int num = 0;
    
    memcpy(local_iv, iv, BF_BLOCK);
    
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
        BF_cfb64_encrypt(buffer, buffer, bytes_read, key, local_iv, &num, BF_ENCRYPT);
        fwrite(buffer, 1, bytes_read, out);
    }
    
    return 0;
}

int decrypt_file_cfb(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv) {
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;
    unsigned char local_iv[BF_BLOCK];
    int num = 0;
    
    memcpy(local_iv, iv, BF_BLOCK);
    
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
        BF_cfb64_encrypt(buffer, buffer, bytes_read, key, local_iv, &num, BF_DECRYPT);
        fwrite(buffer, 1, bytes_read, out);
    }
    
    return 0;
}

int encrypt_file_ofb(FILE *in, FILE *out, BF_KEY *key, unsigned char *iv) {
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;
    unsigned char local_iv[BF_BLOCK];
    int num = 0;
    
    memcpy(local_iv, iv, BF_BLOCK);
    
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, in)) > 0) {
        BF_ofb64_encrypt(buffer, buffer, bytes_read, key, local_iv, &num);
        fwrite(buffer, 1, bytes_read, out);
    }
    
    return 0;
}

int process_file(Config *config) {
    FILE *in = NULL, *out = NULL;
    BF_KEY bf_key;
    int result = -1;
    
    /* Открытие файлов */
    in = fopen(config->input_file, "rb");
    if (!in) {
        fprintf(stderr, "Ошибка: Не удалось открыть входной файл '%s'\n", config->input_file);
        goto cleanup;
    }
    
    out = fopen(config->output_file, "wb");
    if (!out) {
        fprintf(stderr, "Ошибка: Не удалось создать выходной файл '%s'\n", config->output_file);
        goto cleanup;
    }
    
    /* Инициализация ключа */
    BF_set_key(&bf_key, config->key_len, config->key);
    
    if (config->verbose) {
        printf("Операция: %s\n", config->operation == OP_ENCRYPT ? "Шифрование" : "Дешифрование");
        printf("Режим: ");
        switch (config->mode) {
            case MODE_ECB: printf("ECB\n"); break;
            case MODE_CBC: printf("CBC\n"); break;
            case MODE_CFB: printf("CFB\n"); break;
            case MODE_OFB: printf("OFB\n"); break;
        }
        printf("Длина ключа: %d байт\n", config->key_len);
        if (config->mode != MODE_ECB) {
            printf("IV: ");
            print_hex(config->iv, BF_BLOCK);
        }
    }
    
    /* Обработка в зависимости от режима */
    switch (config->mode) {
        case MODE_ECB:
            if (config->operation == OP_ENCRYPT) {
                result = encrypt_file_ecb(in, out, &bf_key);
            } else {
                result = decrypt_file_ecb(in, out, &bf_key);
            }
            break;
            
        case MODE_CBC:
            if (config->operation == OP_ENCRYPT) {
                result = encrypt_file_cbc(in, out, &bf_key, config->iv);
            } else {
                result = decrypt_file_cbc(in, out, &bf_key, config->iv);
            }
            break;
            
        case MODE_CFB:
            if (config->operation == OP_ENCRYPT) {
                result = encrypt_file_cfb(in, out, &bf_key, config->iv);
            } else {
                result = decrypt_file_cfb(in, out, &bf_key, config->iv);
            }
            break;
            
        case MODE_OFB:
            result = encrypt_file_ofb(in, out, &bf_key, config->iv);
            break;
    }
    
    if (result == 0 && config->verbose) {
        printf("Готово!\n");
    }
    
cleanup:
    if (in) fclose(in);
    if (out) fclose(out);
    
    return result;
}

int main(int argc, char *argv[]) {
    Config config;
    
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }
    
    if (parse_arguments(argc, argv, &config) != 0) {
        return 1;
    }
    
    if (process_file(&config) != 0) {
        fprintf(stderr, "Ошибка при обработке файла\n");
        return 1;
    }
    
    return 0;
}

