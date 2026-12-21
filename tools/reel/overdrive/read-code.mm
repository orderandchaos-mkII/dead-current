// macOS check using the system QR decoder, independent of the Node encoder.
#import <Foundation/Foundation.h>
#import <CoreImage/CoreImage.h>
#include <cstdio>
int main(int argc,char **argv){
 @autoreleasepool{
  CIContext *context=[CIContext contextWithOptions:@{kCIContextUseSoftwareRenderer:@YES}];
  CIDetector *decoder=[CIDetector detectorOfType:CIDetectorTypeQRCode context:context
                        options:@{CIDetectorAccuracy:CIDetectorAccuracyHigh}];
  for(int i=1;i<argc;++i){
   NSURL *url=[NSURL fileURLWithPath:[NSString stringWithUTF8String:argv[i]]];
   CIImage *image=[CIImage imageWithContentsOfURL:url];
   if(!image)return 2;
   NSArray *hits=[decoder featuresInImage:image];
   if(hits.count!=1){fprintf(stderr,"Expected a single readable code in %s\n",argv[i]);return 1;}
   CIQRCodeFeature *found=hits[0];
   puts(found.messageString.UTF8String);
  }
 }
 return 0;
}
