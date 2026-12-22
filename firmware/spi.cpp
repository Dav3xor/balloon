#include <RadioLib.h>
#include "radio.h"
#include "messages.h"
#include "FS.h"
#include "SD.h"
#include "SPI.h"
#include "bitmap.h"
#include "scheduler.h"
#include "wishlist.h"

#define SD_CS_PIN 21

uint32_t picture_taken=0;
bool sdcard_working = false;



#define CHUNK_SIZE 4096
void writeFile(fs::FS &fs, const char *path, uint8_t *data, size_t len){
  
  if(!sdcard_working){
    Serial.println("No sd card, not writing file\n");
    return;
  }
  
  Serial.printf("Writing file: %s\r\n", path);

  File file = fs.open(path, FILE_WRITE);
  if(!file){
    Serial.println("- failed to open file for writing");
    return;
  }

  size_t num_chunks = len/CHUNK_SIZE;
  uint32_t i=0;
  for (i=0; i<num_chunks; i++) {
    int result=file.write(&data[i*CHUNK_SIZE],CHUNK_SIZE);
    if (result < CHUNK_SIZE) {
        Serial.printf("Write failed! Expected %d bytes, wrote %d\n", CHUNK_SIZE, result);
        break;
        // Check standard error codes
    }
    yield();
  }
  // write the leftover bytes...
  if(i*CHUNK_SIZE < len){
    file.write(&data[(i+1)*512],len-(i*CHUNK_SIZE));
  }
  file.close();
  Serial.println("- file written");
}

void overwriteFile(fs::FS &fs, const char *path, size_t offset, const uint8_t *buf, size_t len) {
  if (!sdcard_working) {
    Serial.println("FILE IO (SPI): no sd card, not overwiting file\n");
    return;
  }

  // Open in "r+" mode: opens an existing file for both reading and writing without truncating it
  File file = fs.open(path, "r+");
  
  if (!file) {
    Serial.println("FILE IO (SPI): failed to open file (it must already exist for r+ mode)");
    return;
  }

  // Move the file cursor to the exact byte position you want to overwrite
  if (!file.seek(offset)) {
    Serial.println("FILE IO (SPI): seek failed (offset may be past end of file)");
    file.close();
    return;
  }

  // Write the new bytes directly over the existing bytes
  size_t written = file.write(buf, len);
  Serial.printf("FILE IO (SPI): file write written = %d\n",written);
  // Flush and close to ensure changes are committed to the SD card
  file.close();
  //Serial.printf("FILE IO (SPI: overwrote %u bytes at offset %u\n", written, offset);
}

void appendFile(fs::FS &fs, const char *path, const uint8_t *buf, size_t len){
  if (!sdcard_working) {
    Serial.println("FILE IO (SPI): no sd card, not appending file\n");
    return;
  }
  // 2. Appending Binary Data
  File binFile = SD.open(path, FILE_APPEND);
  if (!binFile) {
    Serial.printf("FILE IO (SPI): failed to append to file %s\n",path);
  } else {
    binFile.write(buf, len);
    binFile.close();
  }

}
void readFile(fs::FS &fs, const char* path, uint8_t *buf, size_t offset, size_t length) {
  Serial.printf("FILE IO (SPI): reading file - %s offset = %d  length = %d\n",path, offset, length);
  if(!sdcard_working) {
    Serial.print("FILE IO (SPI): no SD card, file not read\n");
    return;
  }

  File f = fs.open(path, FILE_READ);

  if (!f) {
    Serial.printf("FILE IO (SPI): failed to open file to read - %s\n",path);
    return;
  }

  

  if (offset > f.size()) {
    Serial.printf("FILE IO (SPI): attempt to seek past end of file - file size = %d, seek = %d",offset,f.size());
    f.close();
    return;
  }

  f.seek(offset);


  size_t bytesRead = f.read(buf, length);
  if (bytesRead != length) {
    Serial.printf("FILE IO (SPI): read of length %d only read %d bytes\n",length,bytesRead);
  }


  f.close();
}


void write_scoreboard(fs::FS &fs) {
  uint8_t buf[SCOREBOARD_HEADER_SIZE];
  size_t len = sizeof(scoreboard);

  if(len > SCOREBOARD_HEADER_SIZE) {
    Serial.printf("SCOREBOARD: write to scoreboard file too big: %d\n",len);
  }

  if(!sdcard_working) {
    Serial.printf("SCOREBOARD: no sd card\n");
  }

  memset((void *)&buf, 0, SCOREBOARD_HEADER_SIZE);
  memcpy((void *)&buf, (const void *)&scoreboard, len);

  // if the scoreboard file doesn't exist, copy over the existing initialized one
  if(fs.exists("/scoreboard")) {
    overwriteFile(fs,"/scoreboard",0,buf,SCOREBOARD_HEADER_SIZE);
  } else {
    writeFile(fs,"/scoreboard",buf,SCOREBOARD_HEADER_SIZE);
  }
  Serial.println("SCOREBOARD: scoreboard written");
}

void read_scoreboard(fs::FS &fs){
  
  if(!sdcard_working) {
    Serial.print("No SD card, file not read\n");
    return;
  }

  if(!fs.exists("/scoreboard")) {
    Serial.printf("SCOREBOARD (SPI): scoreboard doesn't exist, writing a new one\n");
    write_scoreboard(fs);
  }
  readFile(fs, "/scoreboard", (uint8_t *)&scoreboard, 0, sizeof(scoreboard));
}

void write_image(fs::FS &fs, uint8_t *bitmap, size_t bitmap_len, uint32_t timestamp, uint16_t target_id) {
  char filename[50];
  uint8_t buf[SCOREBOARD_IMAGE_SIZE];
  ScoreboardImage image = {
    .target_id = target_id
  };
  size_t scoreboard_image_len = sizeof(ScoreboardImage);
  
  scoreboard.num_pictures += 1;
  snprintf(filename, 49, "/image-%d-%d.bin", scoreboard.num_pictures, target_id);
  writeFile(fs, filename, bitmap, bitmap_len);
  write_scoreboard(fs);
  Serial.println("1");
  memset((void *)&buf, 0, SCOREBOARD_IMAGE_SIZE);
  Serial.println("2");
  memcpy((void *)&buf, (const void *)&image, scoreboard_image_len);
  Serial.println("3");
  appendFile(fs,"/scoreboard",buf,SCOREBOARD_IMAGE_SIZE);
  Serial.println("4");
  
}

void SPITask(void* parameter) {
  Serial.print("SPI Task is running on Core: ");
  Serial.println(xPortGetCoreID());  // Prints which core it is running on
  
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println("File IO (SPI): ----------------------------------------------------------------------------");
    Serial.println("File IO (SPI): ----------------------------------------------------------------------------");
    Serial.println("File IO (SPI): ----------------------------------------------------------------------------");
    Serial.println("File IO (SPI): ------------------------INSERT THE SD CARD YOU DUMMY------------------------");
    Serial.println("File IO (SPI): ----------------------------------------------------------------------------");
    Serial.println("File IO (SPI): ----------------------------------------------------------------------------");
    Serial.println("File IO (SPI): ----------------------------------------------------------------------------");
    sdcard_working = false;
  } else {
    Serial.println("SD card successfully mounted");
    sdcard_working = true;
  }
  /*
  // Initialize LittleFS (the filesystem on the internal flash ram)
  if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
    Serial.println("LittleFS Mount Failed");
  }
  */


  for (;;) {
    SPIMessage cur_message;
    if( xQueueReceive( SPIQueue,
                        &( cur_message),
                        portMAX_DELAY)) {
      switch(cur_message.type) {
        case SPI_BOOT:
          Serial.printf("BOOT (SPI): Reading Scoreboard (%d) %s\n",scoreboard.reboots,scoreboard.messages[0]);
          read_scoreboard(SD);
          Serial.printf("BOOT (SPI): Reading Scoreboard (%d)\n",scoreboard.reboots,scoreboard.messages[0]);
          scoreboard.reboots+=1;
          write_scoreboard(SD);
          Serial.printf("BOOT (SPI): This is boot #%d\n",scoreboard.reboots);
          break;
        case SPI_WRITE_IMG_MSG:
          if(picture_taken == 0){
            //checksum(cur_message.msg.write_img.uncompressed, CAM_OUTBUFSIZE);
            Serial.println("RUNNING (SPI): saving picture...");
            unsigned long startTime = micros();
            write_image(SD, 
                        cur_message.msg.write_img.uncompressed, 
                        cur_message.msg.write_img.uncomp_len, 
                        cur_message.msg.write_img.timestamp,
                        cur_message.msg.write_img.target_id);

            //checksum(cur_message.msg.write_img.uncompressed, 
            //         cur_message.msg.write_img.uncomp_len);
            Serial.printf("RUNNING (SPI): saving image elapsed: %d",micros()-startTime);
            Serial.printf("RUNNING (SPI): size - %d\n", cur_message.msg.write_img.uncomp_len);
            CameraMessage file_written = {FILE_WRITTEN_MSG};
            xQueueSend(CameraQueue,
                       ( void * ) &file_written, 
                       ( TickType_t ) 0 );
            picture_taken += 1;
          }
          break;
        }
    }

  }
}


