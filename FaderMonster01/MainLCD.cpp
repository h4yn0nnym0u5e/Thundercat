#include "header.h"

#define WHICHMEM FLASHMEM
//========================================================================
//
//             888             888    d8b          
//             888             888    Y8P          
//             888             888                 
//    .d8888b  888888  8888b.  888888 888  .d8888b 
//    88K      888        "88b 888    888 d88P"    
//    "Y8888b. 888    .d888888 888    888 888      
//         X88 Y88b.  888  888 Y88b.  888 Y88b.    
//     88888P'  "Y888 "Y888888  "Y888 888  "Y8888P 
//
FlexIOSPI SPIflex(MAINLCD_SPI_PINS, -1); // Setup on (int mosiPin, int misoPin, int sckPin, int csPin=-1) :

static TFT_eSPI tft = TFT_eSPI(240,320,SPIflex,MAINLCD_CS);
static TFT_eSprite sprite{&tft}; // sprite for off-screen rendering
static TFT_eSprite animationSprite{&tft}; // sprite for animation

LittleFS_SPIFram FRAMfs;

//----------------------------------------------------------------------------
//
//    888 d8b 888    888    888          8888888888 .d8888b.  
//    888 Y8P 888    888    888          888       d88P  Y88b 
//    888     888    888    888          888       Y88b.      
//    888 888 888888 888888 888  .d88b.  8888888    "Y888b.   
//    888 888 888    888    888 d8P  Y8b 888           "Y88b. 
//    888 888 888    888    888 88888888 888             "888 
//    888 888 Y88b.  Y88b.  888 Y8b.     888       Y88b  d88P 
//    888 888  "Y888  "Y888 888  "Y8888  888        "Y8888P"  
//
WHICHMEM
bool MainLCDtask::initFS(void)
{
  bool ok = false;
  float retry = 5.0f;
  int tries = 0;

  pinMode(MRAM_CS, arduino::OUTPUT);
  digitalWriteFast(MRAM_CS, arduino::HIGH);
  vTaskDelay(5);

  for (int i=0;i<8;i++)
  {
    // can't wrap this in a critical section!
    ok = FRAMfs.begin(MRAM_CS, SPIflex, false);
    tries++;
    if (ok) break;
    vTaskDelay((int) retry);
    retry *= 2.0f;
  }

  if (ok) // use FlexIOSPI, configured above
  {
    const size_t uidsz = 19;
    uint8_t buffer[uidsz];

    FRAMfs.getUniqueID(buffer,uidsz);

    Serial.printf("MRAM mfr ID: %02X %02X; unique ID: ", buffer[3], buffer[4]);
    for (size_t i=5;i<uidsz;i++)
      Serial.printf("%02X ", buffer[i]);
    Serial.printf("\nStorage list initialized at %ums, %d %s.\n", millis(), tries, tries==1?"try":"tries");
  }//  MTP.addFilesystem(FRAMfs, FRAMfs.name());
  else
    Serial.printf("\nStorage not added for pin %d", MRAM_CS);
    
  return ok;    
}

//================================================================
//
//     .d888 d8b 888                                     
//    d88P"  Y8P 888                                     
//    888        888                                     
//    888888 888 888  .d88b.  .d8888b  888  888 .d8888b  
//    888    888 888 d8P  Y8b 88K      888  888 88K      
//    888    888 888 88888888 "Y8888b. 888  888 "Y8888b. 
//    888    888 888 Y8b.          X88 Y88b 888      X88 
//    888    888 888  "Y8888   88888P'  "Y88888  88888P' 
//                                          888          
//                                     Y8b d88P          
//                                      "Y88P"           
//
// Could be any filesystem; buffers could be PSRAM
#define NAME_BUFFER_SIZE (MAX_FILES*(MAX_FILE_PATH+1))
static char  nameBuffer[NAME_BUFFER_SIZE];
static PathPtr pNames[MAX_FILES];
FileSys fileSys(pNames, MAX_FILES, nameBuffer, MAX_FILE_PATH);
#undef NAME_BUFFER_SIZE

int FileSys::loadPaths(FS& fs, const char* path, const char* extn /* nullptr */)
{
  int extl = nullptr == extn ? 0 : strlen(extn);
taskENTER_CRITICAL();
  File dir = fs.open(path);
taskEXIT_CRITICAL();
  if (dir)
  {
    File entry;

    count = 0;

// Serial.printf("    Opened %s OK\n", path);
    while (1)
    {
taskENTER_CRITICAL();
      entry = dir.openNextFile();
taskEXIT_CRITICAL();
      if (!entry)
        break;

      do
      {
        if (entry.isDirectory())
          break;

        const char* p = entry.name();
        int l = strlen(p);

        if (0 != extl)
        {
          if (extl+2 > l) // no room for 'x.extn', can't match!
            break;
          if (0 != strcmp(p+l-extl, extn))  // extension doesn't match
            break;
          if ('.' != p[l-extl-1]) // no dot separator
            break;
        }

        if (l > maxPathSize) // path too long for an entry
          break;

        // all OK, make a new entry
        pPaths[count].path = pathBuffer+count*(maxPathSize+1);
        strcpy(pPaths[count].path, p);
        count++;
      } while (0);
      
taskENTER_CRITICAL();
      entry.close();
taskEXIT_CRITICAL();
      if (count >= max) // run out of room?
        break;
    }
    dir.close();
  }
  else
    count = -1;

#if 1
  if (count > 1)
    KickSort<PathPtr>::quickSort(pPaths, count);
#endif

  return count;    
}

int FileSys::getPathNumber(const char* path)
{
  int result = -1;
// Serial.printf("Looking for %s ... ", path);
  if (nullptr != path)
    for (int i=0;i < count && result < 0;i++)
    {
      if (0 == strcmp(path, pPaths[i].path))
        result = i;
    }
// Serial.printf("%sfound at %d\n", result < 0 ? "not":"", result);
  return result;    
}

 
//----------------------------------------------------------------------------
//
//                      888 888 888                        888      
//                      888 888 888                        888      
//                      888 888 888                        888      
//     .d8888b  8888b.  888 888 88888b.   8888b.   .d8888b 888  888 
//    d88P"        "88b 888 888 888 "88b     "88b d88P"    888 .88P 
//    888      .d888888 888 888 888  888 .d888888 888      888888K  
//    Y88b.    888  888 888 888 888 d88P 888  888 Y88b.    888 "88b 
//     "Y8888P "Y888888 888 888 88888P"  "Y888888  "Y8888P 888  888 
//
// callback executed within ISR when DMA SPI transfer completes
static void TFTdmaDoneCB(FlexIOSPI* pFlex)
{
  BaseType_t xHigherPriorityTaskWoken = pdFALSE; 
//  bool inISR = (SCB_ICSR & SCB_ICSR_VECTACTIVE_Msk) != 0;

  xTaskNotifyFromISR(mainLCDtask.handle, 
                     1, eSetBits,
                     &xHigherPriorityTaskWoken);
  portYIELD_FROM_ISR( xHigherPriorityTaskWoken );  
}

//========================================================================
//
//                     d8b                   888            
//                     Y8P                   888            
//                                           888            
//    88888b.  888d888 888 888  888  8888b.  888888 .d88b.  
//    888 "88b 888P"   888 888  888     "88b 888   d8P  Y8b 
//    888  888 888     888 Y88  88P .d888888 888   88888888 
//    888 d88P 888     888  Y8bd8P  888  888 Y88b. Y8b.     
//    88888P"  888     888   Y88P   "Y888888  "Y888 "Y8888  
//    888                                                   
//    888                                                   
//    888                                                   
//
// Task-level code: block until DMA is complete
bool MainLCDtask::TFTdmaWait(int pixels)
{
  bool timedOut = false;
  uint32_t notifiedValue;
  uint32_t SPIclk = SPIflex.getSCKrate(); // normally 60'000'000 ... but
  const float pixelsToMicros = 0.3f * 60'000'000 / SPIclk;
  int ticks = 2 + (int)(pixels * pixelsToMicros / 1000.0f);
  // wait for notification from async TFT_eSPI library
  xTaskNotifyStateClear(nullptr);
//Serial.printf(" wait for %d ticks ", ticks);
  timedOut = pdPASS != xTaskNotifyWait(0, UINT32_MAX, 
                                       &notifiedValue,
                                       ticks /* portMAX_DELAY */);
//Serial.print("notified ");
  if (timedOut)
  {
    //Serial.print("********** timeout *********** ");
    SPIflex.killTransfer();
    timeoutCount++;
  }

  bool stalled = tft.dmaBusy();
  for (int i=0;i<5 && stalled;i++)
  {
    vTaskDelay(1);
    stalled = tft.dmaBusy();
  }

  if (stalled && !timedOut)
  {
    //Serial.print("********** stalled *********** ");
    timedOut |= stalled;
    stallCount++;
  }

  // now we can...
  tft.dmaWait(!timedOut); // ...tidy up...
  tft.endWrite();         // ...and release the SPI bus

  return timedOut;
}


//----------------------------------------------------------------------------
// actual method used to do the update
int updateCount;
InterTaskRequest::Result MainLCDtask::doUpdateDirty(void* pDisplay)
{
    TFT_eSprite& display = *((TFT_eSprite*) pDisplay);

    InterTaskRequest::Result result = InterTaskRequest::Result::done;
    int32_t x,y,w,h;
    uint16_t* src = (uint16_t*) display.getPointer();
    int sw = display.width();
    
    // this has to be atomic, just in 
    // case the caller is badly-behaved - 
    // it shouldn't queue another update
    // until this one is complete
    taskENTER_CRITICAL();
    bool isDirty = display.getDirtyArea(x,y,w,h);
    display.clearDirtyArea();
    taskEXIT_CRITICAL();
    //Serial.printf("Dirty area: %dx%d @ %d,%d (%s)\n", w,h,x,y, isDirty?"dirty":"clean");

    // need a valid sprite and buffer, and sprite has to need updating
    if (nullptr != src && nullptr != DMAbuffer && isDirty)
    {
        int pixels = w*h;
#if 1
// Doesn't seem to be needed with FlexIOSPI:
// wrong: 1x1 foxes it!
        if (pixels < 2) // stupidly small!
        {
          // Serial.printf("fudged %dx%d\n", w,h);
          int fudge = 1;
          w += fudge;
          if (x+w > display.width())
              x -= fudge;
          h += fudge;           
          if (y+h > display.height())
              y -= fudge;
        }
#endif // 0
        uint16_t* dst = DMAbuffer;
        src += y*sw + x;
        for (int i=0;i<h;i++)
        {
            memcpy(dst, src, w*sizeof *src);
            dst += w;
            src += sw;
        }

        bool pushNeeded = true;
        while (pushNeeded) 
        {
          display.startWrite();
          updateCount++;
          display.pushImageDMA(x,y,w,h,DMAbuffer);
          pushNeeded = TFTdmaWait(w*h); // suspend until DMA completes, then tidy up
#if 0          
          Serial.print('q');
          if (pushNeeded)
          {
            // pauseOutput = true;
  Serial.printf("%d : %d : %dx%d @ %d,%d (%d)\n", timeoutCount, updateCount, w,h,x,y, w*h);
            //tft.fillRect(0,0,tft.width(), tft.height() - 25, TFT_RED);
            tft.fillRect(1+(timeoutCount-1)*10,221,8,18, TFT_BLUE);
            tft.fillRect(320 - stallCount*10 + 1,221,8,18, TFT_GREEN);
          }
#endif // including debug code          
        } 
    }

    return result;
}

// record and restore last-used settings
static const char* settingsRecord = "lastSettings.csv", *settingsTmp = "lastSettings.tmp";

//----------------------------------------------------------------------------
/**
 * Record current settings for later restoration on re-boot.
 * If the fileName is non-null it's used as the current scene filename
 */
WHICHMEM
bool MainLCDtask::recordLastSetting(const char* fileName, int tries /* 3 */)
{
  bool result = false;

  while (0 != tries && !result)
  {
//Serial.print("Remove tmp ..."); Serial.flush();
taskENTER_CRITICAL();
    FRAMfs.remove(settingsTmp); // just in case
taskEXIT_CRITICAL();
//Serial.print("create tmp ..."); Serial.flush();
taskENTER_CRITICAL();
    File f = FRAMfs.open(settingsTmp, FILE_WRITE_BEGIN);
taskEXIT_CRITICAL();
    if (f)
    {
      if (nullptr == fileName)
        fileName = "<pedal settings>";
      else
        Settings::safe_strncpy(faderMonsterLast.scene, fileName, sizeof faderMonsterLast.scene);
//Serial.printf("last used is %s ...", fileName); Serial.flush();

      // write to the file
      Settings::save(f, faderMonsterLast);
//Serial.print("saved to tmp ..."); Serial.flush();

taskENTER_CRITICAL();
      f.close();
taskEXIT_CRITICAL();
//Serial.print("closed tmp ..."); Serial.flush();
taskENTER_CRITICAL();
      result = FRAMfs.remove(settingsRecord) && FRAMfs.rename(settingsTmp, settingsRecord);
taskEXIT_CRITICAL();
    }

    if (result)
      Serial.printf("Wrote '%s' to '%s'\n", fileName, settingsRecord);
    else
      Serial.printf("Failed to write '%s' to '%s'\n", fileName, settingsRecord);

    tries--;
    if (!result) vTaskDelay(2);
  }

  return result;
}

WHICHMEM
bool MainLCDtask::restoreLastSetting(void)
{
  bool result = false;
  const char* badString = settingsRecord;
taskENTER_CRITICAL();
  File f = FRAMfs.open(settingsRecord, FILE_READ);
taskEXIT_CRITICAL();
  if (f)
  {
    int fields = Settings::load(f, faderMonsterLast);
taskENTER_CRITICAL();
    f.close();
taskEXIT_CRITICAL();
Serial.printf("%s - %d fields; closed file\n", settingsRecord, fields); Serial.flush();
    badString = "field count";
    if (fields > 0)
    {
      loadWasManual = false;
      result = doLoadSettings(faderMonsterLast.scene) == InterTaskRequest::Result::done;
      badString = faderMonsterLast.scene;
    }
  }

  if (!result)
    Serial.printf("Failed to read from %s\n", badString);

  return result;
}

// save settings to CSV file
WHICHMEM
InterTaskRequest::Result MainLCDtask::doSaveSettings(void* _fileName)
{
  const char* fileName = (char*) _fileName;
  bool ok = false;

  if (nullptr != fileName)
  {
taskENTER_CRITICAL();
    File f = FRAMfs.open(fileName,FILE_WRITE_BEGIN); // overwrite
taskEXIT_CRITICAL();
    if (f)
    {
      Settings::save(f, faderMonsterSettings);
taskENTER_CRITICAL();
      f.truncate(f.position());
      f.close();
taskEXIT_CRITICAL();
      Serial.printf("Saved to '%s'\n", fileName);
      ok = true;
    }
    else
      Serial.printf("Failed to save '%s'\n", fileName);
  }
  else
    ok = true;

  if (ok)
    ok = recordLastSetting(fileName);

  return ok ? InterTaskRequest::Result::done 
            : InterTaskRequest::Result::failed;
}

// load settings from CSV file
WHICHMEM
InterTaskRequest::Result MainLCDtask::doLoadSettings(void* _fileName)
{
  const char* fileName = (char*) _fileName;
  InterTaskRequest::Result result = InterTaskRequest::Result::failed;

  Serial.printf("Load from '%s'\n", fileName);

taskENTER_CRITICAL();
  File f = FRAMfs.open(fileName,FILE_READ);
taskEXIT_CRITICAL();
  if (f)
  {
    int fields = Settings::load(f, faderMonsterSettings);
taskENTER_CRITICAL();
    f.close();
taskEXIT_CRITICAL();
Serial.printf("%s - %d fields; closed file\n", fileName, fields); Serial.flush();
    result = InterTaskRequest::Result::done;

    if (loadWasManual)
      recordLastSetting(fileName);
  }

  return result;
}

// delete CSV file of settings
WHICHMEM
InterTaskRequest::Result MainLCDtask::doDeleteSettings(void* _fileName)
{
  const char* fileName = (char*) _fileName;
  InterTaskRequest::Result result = InterTaskRequest::Result::failed;
  int fileNum = fileSys.getPathNumber(fileName+2); // find its file number, skipping the s/ folder name

taskENTER_CRITICAL();
  bool deleted = FRAMfs.remove(fileName);
taskEXIT_CRITICAL();
  if (deleted)
  {
    int fsc = fileSys.getCount() - 1; // there's one fewer, in reality!
    int newFileNum = fileNum+1;
    if (0 == strcmp(fileName, faderMonsterLast.scene) // deleted last-loaded scene!
     && fsc > 0) // but there is a fallback scene available
    {
      char buf[MAX_FILE_PATH+1];
      if (newFileNum >= fsc) // can't keep file number the same, we deleted the last one
        newFileNum -= 2;

      sprintf(buf,"s/%s",fileSys.getPath(newFileNum)); // lie about last-loaded scene; best we can do
      recordLastSetting(buf);
    }
Serial.printf("Deleted '%s'\n", fileName);
    result = InterTaskRequest::Result::done;
  }
else Serial.printf("Failed to delete '%s'\n", fileName);

  return result;
}

// rename CSV file of settings
// we fail if the target file exists
WHICHMEM
InterTaskRequest::Result MainLCDtask::doRenameSettings(void* _fileMatch)
{
  const FileMatch& fileMatch = *((FileMatch*) _fileMatch); // hack: .path is old, .extn is new file name
  InterTaskRequest::Result result = InterTaskRequest::Result::failed;

taskENTER_CRITICAL();
  bool renamed = FRAMfs.rename(fileMatch.path, fileMatch.extn);
taskEXIT_CRITICAL();
  if (renamed)
  {
    if (0 == strcmp(fileMatch.path, faderMonsterLast.scene)) // renamed last-loaded scene!
      recordLastSetting(fileMatch.extn); // update our records
Serial.printf("Renamed '%s' to '%s'\n", fileMatch.path, fileMatch.extn);
    result = InterTaskRequest::Result::done;
  }
else Serial.printf("Failed to rename '%s'\n", fileMatch.path);

  return result;
}

// re-load the file list
WHICHMEM
InterTaskRequest::Result MainLCDtask::doUpdateFileList(void* _fileMatch)
{
  const FileMatch& fileMatch = *((FileMatch*) _fileMatch);
  InterTaskRequest::Result result = InterTaskRequest::Result::failed;

  fileSys.loadPaths(FRAMfs, fileMatch.path, fileMatch.extn);

  return result;
}

//========================================================================
//
//                      888      888 d8b          
//                      888      888 Y8P          
//                      888      888              
//    88888b.  888  888 88888b.  888 888  .d8888b 
//    888 "88b 888  888 888 "88b 888 888 d88P"    
//    888  888 888  888 888  888 888 888 888      
//    888 d88P Y88b 888 888 d88P 888 888 Y88b.    
//    88888P"   "Y88888 88888P"  888 888  "Y8888P 
//    888                                         
//    888                                         
//    888                                         
//
// functions called by client task to queue a request
// returns reference to the request, so we can interrogate it
// for success immediately
InterTaskRequest& MainLCDtask::updateDirty(InterTaskRequest& req,  // request to be filled in
                                            TFT_eSprite& display,  // sprite requiring update to display
                                            TickType_t timeout)
{
    requestPayload payload{&MainLCDtask::doUpdateDirty, &display};
    RequestQueue<MainLCDtask, requestPayload>::queueEntry entry{&req,payload};

    if (display.isDirty())
    {
      reqQueue.request(entry, timeout);      // queue the request, if inactive
    }
    else 
      req.status = InterTaskRequest::Result::done; // nothing to do, so it's done!

    return req;
}


WHICHMEM
InterTaskRequest& MainLCDtask::sendPayload(InterTaskRequest& req, requestPayload& payload, TickType_t timeout)
{
    RequestQueue<MainLCDtask, requestPayload>::queueEntry entry{&req,payload};
    reqQueue.request(entry, timeout);      // queue the request, if inactive
    return req;
}


WHICHMEM
InterTaskRequest& MainLCDtask::saveSettings(InterTaskRequest& req,  // request to be filled in
                                            char* fileName,         // name for file
                                            TickType_t timeout)
{
    requestPayload payload{&MainLCDtask::doSaveSettings, fileName};
    opIsSave = true;
    return sendPayload(req, payload, timeout);
}


WHICHMEM
InterTaskRequest& MainLCDtask::loadSettings(InterTaskRequest& req,  // request to be filled in
                                            char* fileName,         // name for file
                                            TickType_t timeout)
{
    requestPayload payload{&MainLCDtask::doLoadSettings, fileName};
    opIsSave = false;
    loadWasManual = true;
    return sendPayload(req, payload, timeout);
}


WHICHMEM
InterTaskRequest& MainLCDtask::deleteSettings(InterTaskRequest& req,  // request to be filled in
                                            char* fileName,         // name for file
                                            TickType_t timeout)
{
    requestPayload payload{&MainLCDtask::doDeleteSettings, fileName};
    opIsSave = false;
    return sendPayload(req, payload, timeout);
}


WHICHMEM
InterTaskRequest& MainLCDtask::renameSettings(InterTaskRequest& req,  // request to be filled in
                                            FileMatch& filesFromTo,   // old and new file names
                                            TickType_t timeout)
{
    requestPayload payload{&MainLCDtask::doRenameSettings, &filesFromTo};
    opIsSave = false;
    loadWasManual = true;
    return sendPayload(req, payload, timeout);
}


WHICHMEM
InterTaskRequest& MainLCDtask::updateFileList(InterTaskRequest& req,  // request to be filled in
                                              FileMatch& match,       // path and extension
                                              TickType_t timeout)
{
    requestPayload payload{&MainLCDtask::doUpdateFileList, &match};
    return sendPayload(req, payload, timeout);
}

//========================================================================
//
//    d8b          d8b 888    
//    Y8P          Y8P 888    
//                     888    
//    888 88888b.  888 888888 
//    888 888 "88b 888 888    
//    888 888  888 888 888    
//    888 888  888 888 Y88b.  
//    888 888  888 888  "Y888 
//
//----------------------------------------------------------------------------
WHICHMEM
void MainLCDtask::initDisplayPins(void)
{
  pinMode(MAINLCD_BL,arduino::OUTPUT);
  pinMode(MAINLCD_CS,arduino::OUTPUT);

  // turn backlight off
  digitalWriteFast(MAINLCD_BL, arduino::LOW);
}


// elapsedMicros eu;
WHICHMEM
bool MainLCDtask::doAphase(int& phase)
{
  int newPhase = tft.phasedInit(0, phase);
  if (newPhase != phase)
  {
//    Serial.printf("%d: tft #%d -> phase %d\n", (int) eu, i, newPhase);
    phase = newPhase;    
  }

  return newPhase < 0;
}


WHICHMEM
void MainLCDtask::phasedInit(void)
{
  elapsedMillis em = 0;
  int phase{0};
  bool finished = false;

  while (!finished)
  {
    finished = true;
    finished &= doAphase(phase);
    vTaskDelay(1);
  }
  Serial.printf("[%d] Main LCD phased init - took %dms\n", micros(), (int) em);

  // FlexIOSPI-specific stuff --------------------------------------------
  // This gives us a base clock of 120MHz:
  SPIflex.flexIOHandler()->setClock(120'000'000.0f);

  uint32_t clk = SPIflex.flexIOHandler()->computeClockRate();
  Serial.printf("Updated Flex IO speed: %u; SPI clock will be an integer division of %u\n", clk, clk/2);
  SPIflex.setTransferCallback(TFTdmaDoneCB);
  Serial.printf("SPI clock is %.1fMHz\n", (float) SPIflex.getSCKrate() / 1000000.0f);
  // ---------------------------------------------------------------------

  tft.fillScreen(TFT_DARKGREY);
}

//========================================================================
FLASHMEM
void MainLCDtask::checkOopsie(void)
{
  if (superTask.oopsie)
  {
    tft.setRotation(MAIN_TFT_ROTATION);
    tft.fillScreen(TFT_RED);
    tft.loadFont(FontSetter::BIG_CC);
    tft.setTextColor(TFT_YELLOW, TFT_RED);
    tft.drawString("...oops!",100,100);
    analogWrite(MAINLCD_BL, 255);
    while (1)
      vTaskDelay(100);
  }
}

//========================================================================
//
//    888                      888      
//    888                      888      
//    888                      888      
//    888888  8888b.  .d8888b  888  888 
//    888        "88b 88K      888 .88P 
//    888    .d888888 "Y8888b. 888888K  
//    Y88b.  888  888      X88 888 "88b 
//     "Y888 "Y888888  88888P' 888  888 
//
/*
 * This is the one task that's allowed to 
 * access the main LCD's hardware
 */
WHICHMEM
void MainLCDtask::init(void)
{
  Serial.printf("[%d] main display task: init pins ...\n", micros());
  initDisplayPins();

  // LCD and GT911 share a reset signal, and it requires 
  // specific timings to set the GT911 I²C address. Hence
  // we wait for the touch code to do the reset before we
  // initialise the display.
  touchTask.waitForReset(29);
  
  // ---------------------------------------------------------------------
  phasedInit();  // does phased init then initial screen fill

  // ---------------------------------------------------------------------
  checkOopsie();
  
  // set backlights to full power (640ms)
  Serial.printf("[%d] main backlight ...\n", micros());
  touchADCtask.mainBacklight.set(255);
  /*
  for (int i=1;i<256;i+=2)
  {
      analogWrite(MAINLCD_BL,i);
      vTaskDelay(5);
  }
  */
  // this will depend on your hardware!
  tft.setRotation(MAIN_TFT_ROTATION);
  tft.invertDisplay(true);

  //tft.setSPISpeed(60'000'000);  // done in phasedInit()
  tft.initDMA();
  // ---------------------------------------------------------------------

  // create the DMA buffer
  setDMAbuffer(allocateDMAbuffer(tft.width(), tft.height()));
  //setDMAcompletionISR(sssss);
  // ---------------------------------------------------------------------
  // create sprite buffer in PSRAM
  int w, h;
  sprite.getTFTarea(w,h);
  Serial.printf("Main LCD is %dx%d\n",w,h);
  sprite.createInPSRAM(true);
  animationSprite.createInPSRAM(true);
taskENTER_CRITICAL();
  sprite.createSprite(w,h);
  animationSprite.createSprite(ANIMATION_WIDTH,ANIMATION_HEIGHT);
taskEXIT_CRITICAL();
                
  // basic settings
  sprite.setSpriteSwapBytes(true);
  animationSprite.setSpriteSwapBytes(true);
  
  // ---------------------------------------------------------------------
  // Start the filesystem
  if (initFS())
  {
    vTaskDelay(2);

    { // dump a file at startup ... maybe 
      // quick test - dump a pre-existing file
      int dumped = 999; // don't dump!
      for (int i=0;i<10 && dumped < 1;i++)
      {
        //File f = FRAMfs.open("log.txt", FILE_READ);
  taskENTER_CRITICAL();
        File f = FRAMfs.open("scene-1.csv", FILE_READ);
  taskEXIT_CRITICAL();
        if (f)
        {
          int fch, idx = 0;
          char buf[50];
          Serial.println("=======================");
          do
          {
            // seems to need a critical section
  taskENTER_CRITICAL();
            fch = f.readBytes(buf,sizeof buf - 1);
  taskEXIT_CRITICAL();
            if (fch > 0)
            {
              buf[fch] = 0;
              Serial.print(buf);
            }
            else 
              fch = -1;
          } while (fch >= 0);
          buf[idx] = 0;
          
          
          Serial.print(buf);
  taskENTER_CRITICAL();
          f.close();
  taskEXIT_CRITICAL();
          Serial.println("=======================");
          dumped++;
        }
        else
        {
          Serial.printf("try %d failed; wait %d... ", i+1, i*10);
          vTaskDelay(i*10);
        }
      }
    }
    
    // list scenes at startup
    fileSys.loadPaths(FRAMfs, "s/", "csv"); // needed for scene scroller!
    for (int i=0;i<fileSys.getCount();i++)
      Serial.printf("      %s\n", fileSys.getPath(i));

    Serial.print("    "); // indent...
    restoreLastSetting(); // ...this!
    touchADCtask.setPedalSettings(miscReq, faderMonsterLast.pedalSettings);
  }
  // ---------------------------------------------------------------------


  Serial.printf("[%d] main LCD ready\n", micros());
  initComplete = true;
}


void MainLCDtask::run(void)
{
  init();
  //int colour = 0;
  //elapsedMillis em = 0;
  //reqQueue.xChar = 'x'; // enable to print character when request gets executed
  while (1)
  {
      reqQueue.executeRequest(*this, 10);
      vTaskDelay(1);

      if (zapScreen)
      {
        zapScreen = false;
        tft.fillScreen(TFT_LIGHTGREY);
        stallCount = 0;
        timeoutCount = 0;
      }

      // check whether this task is running
      //cycleLED(em, colour, 0);
  }
}

MainLCDtask mainLCDtask{"mainLCD", 768, nullptr, 
                        1,            // display updates are a fairly low priority
                        tft, sprite,  // actual tft and sprite objects
                        animationSprite,
                        NUM_POTS*4    // allow for 4 requests per strip
                       }; 