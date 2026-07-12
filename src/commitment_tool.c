#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#pragma comment(lib, "bcrypt.lib")
#elif defined(__APPLE__)
#include <stdlib.h>
#else
#error "このプログラムは Windows または macOS 向けです。"
#endif

#include "tanabata_commitment.h"

#define COMMITMENT_FILE "tanabata_commitment.txt"
#define SECRET_KEY_FILE "tanabata_secret_key.txt"

static int secure_random_key(unsigned char key[TANABATA_KEY_BYTES]) {
#ifdef _WIN32
    return BCryptGenRandom(NULL, key, TANABATA_KEY_BYTES,
                           BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
    arc4random_buf(key, TANABATA_KEY_BYTES);
    return 1;
#endif
}

static int write_text_file(const char *path, const char *text) {
    FILE *file = fopen(path, "w");
    if (file == NULL) return 0;
    if (fprintf(file, "%s\n", text) < 0) {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

static int generate_key(void) {
    unsigned char key[TANABATA_KEY_BYTES];
    unsigned char commitment[32];
    char key_text[TANABATA_HEX_LENGTH + 1];
    char commitment_text[65];

    if (!secure_random_key(key)) {
        fprintf(stderr, "OSの安全な乱数を取得できませんでした。\n");
        return 1;
    }
    tanabata_commit(key, commitment);
    tanabata_hex_encode(key, sizeof(key), key_text);
    tanabata_hex_encode(commitment, sizeof(commitment), commitment_text);

    if (!write_text_file(COMMITMENT_FILE, commitment_text)) {
        fprintf(stderr, "公開用ファイルを保存できませんでした。\n");
        return 1;
    }
    if (!write_text_file(SECRET_KEY_FILE, key_text)) {
        remove(COMMITMENT_FILE);
        fprintf(stderr, "秘密キーファイルを保存できませんでした。\n");
        return 1;
    }

    printf("公開用コミットメントを %s に保存しました。\n", COMMITMENT_FILE);
    printf("秘密キーを %s に保存しました。\n", SECRET_KEY_FILE);
    printf("\n手順:\n"
           "1. tanabata_commitment.txt の中身だけを、時刻が残る場所に抽選前に公開します。\n"
           "2. tanabata_secret_key.txt は抽選終了まで公開せず、安全に保管します。\n"
           "3. 抽選後に秘密キーを公開し、抽選プログラムで照合してから抽選します。\n");
    return 0;
}

static int verify_key(void) {
    unsigned char published_commitment[32];
    unsigned char revealed_key[TANABATA_KEY_BYTES];
    unsigned char computed_commitment[32];

    if (!tanabata_read_hex("事前公開済みコミットメント（64桁の16進数）: ", published_commitment) ||
        !tanabata_read_hex("抽選後に開示した秘密キー（64桁の16進数）: ", revealed_key)) {
        fprintf(stderr, "64桁の16進数を正確に入力してください。\n");
        return 1;
    }
    tanabata_commit(revealed_key, computed_commitment);
    if (memcmp(published_commitment, computed_commitment, sizeof(computed_commitment)) != 0) {
        fprintf(stderr, "検証失敗: 秘密キーは事前公開済みコミットメントと一致しません。\n");
        return 1;
    }
    printf("検証成功: 公開後に秘密キーを差し替えていないことを確認しました。\n");
    return 0;
}

int main(void) {
    char line[32];

    printf("1: 秘密キーとコミットメントを生成\n"
           "2: コミットメントを検証\n"
           "選択してください: ");
    if (fgets(line, sizeof(line), stdin) == NULL) return 1;
    if (strcmp(line, "1\n") == 0 || strcmp(line, "1\r\n") == 0) return generate_key();
    if (strcmp(line, "2\n") == 0 || strcmp(line, "2\r\n") == 0) return verify_key();
    fprintf(stderr, "1または2を入力してください。\n");
    return 1;
}
