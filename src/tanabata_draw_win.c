#include <stdio.h>
#include <time.h>
#include <windows.h>

#define TANABATA_DRAW_PROGRAM
#include "tanabata_commitment.h"

#define MAX_PEOPLE 121
#define PICK_COUNT 10

static void print_execution_time(void) {
    time_t now = time(NULL);
    struct tm local;
    char date_time[32];

    if (localtime_s(&local, &now) == 0 &&
        strftime(date_time, sizeof(date_time), "%Y-%m-%d %H:%M:%S", &local) > 0) {
        printf("実行日時: %s\n", date_time);
    }
}

static void draw_numbers(const unsigned char key[TANABATA_KEY_BYTES]) {
    int used[MAX_PEOPLE] = {0};
    tanabata_rng rng;
    int count;

    tanabata_rng_init(&rng, key);
    printf("抽選結果: ");
    for (count = 0; count < PICK_COUNT;) {
        unsigned int number = tanabata_uniform(&rng, MAX_PEOPLE);
        if (!used[number]) {
            printf("%u%s", number, count + 1 == PICK_COUNT ? "\n" : " ");
            used[number] = 1;
            count++;
        }
    }
}

int main(void) {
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
        fprintf(stderr, "照合失敗: このキーは事前公開済みのコミットメントと一致しません。抽選しません。\n");
        return 1;
    }

    print_execution_time();
    printf("照合成功: 抽選前にキーが確定していたことを確認しました。\n");
    for (int count = 5; count > 0; count--) {
        printf("%d\n", count);
        Sleep(1000);
    }
    draw_numbers(revealed_key);
    return 0;
}
