#include <fcntl.h>
#include <stdio.h>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include "bitmap.h"


void compare_bitmaps(uint8_t *b1, uint8_t *b2, size_t len) {
  uint32_t good=0;
  uint32_t bad=0;
  for (int i=0; i<len; i++) {
    if (b1[i] == b2[i]) {
      good += 1;
    } else {
      printf("? %d: %08b - %08b\n",i,b1[i], b2[i]);
      bad += 1;
    }
  }
  printf("compare result:\n");
  printf("good - %d\n", good);
  printf("bad  - %d\n", bad);
}

int main(void) {
  uint8_t bitmap[CAM_OUTBUFSIZE];
  uint8_t bitmap2[CAM_OUTBUFSIZE];
  uint8_t compressed[CAM_OUTBUFSIZE*2];

  int f = open("image.bin", O_RDONLY);
  if(f<0){
    printf("failed to open bitmap\n");
    exit(-1);
  }
  
  ssize_t r = read(f, bitmap, CAM_OUTBUFSIZE);
  if(r != CAM_OUTBUFSIZE) {
    printf("failed to read bitmap\n");
    exit(-1);
  }

  int f2 = open("output.compressed",O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR|S_IWUSR);

  memcpy(bitmap2,bitmap,CAM_OUTBUFSIZE);
 
  
  //for(int i = 0; i<786432; i++) {
  for(int i = 0; i<10; i++) {
    uint32_t y = spiral_index(i);
    uint8_t x = get_spiral_byte(bitmap,i);
    printf("%u\n",y);
  }
  //print_extents();
  //uint16_t val = get_two_bytes(bitmap,100000);
  //set_two_bytes(bitmap2,100000,val);
  
  /*
  compare_bitmaps(bitmap,bitmap2, CAM_OUTBUFSIZE);
  uint32_t consumedlen = compress_RLE_huffman_simple(bitmap, 100, compressed,100);
  printf("consumedlen: %d\n",consumedlen);
  for(int i=0; i<100; i+=2) {
    printf("%02x-%02x\n",compressed[i],compressed[i+1]);

    //printf("%02x",compressed[i]);
  }
  printf("\n");
  */


  for (int i = 0; i < 100; i++) {
    uint8_t x = get_spiral_byte(bitmap, i);
    printf("%02x\n",x);
  }
 
  
  uint32_t loc = 0;
  while(loc < CAM_OUTBUFSIZE) {
    uint8_t cur_byte = get_spiral_byte(bitmap, loc);
    uint8_t repeats  = num_repeats(bitmap, loc);
    write(f2, (void *)&repeats,  1);
    write(f2, (void *)&cur_byte, 1);
    loc += repeats+1;
  }
  
  close(f2);
   


  return 0;
}
