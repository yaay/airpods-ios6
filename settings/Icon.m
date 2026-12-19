// Mac build tool for the original 29 pt iOS 6 sidebar icon.
#import <AppKit/AppKit.h>
static void oval(NSRect r, CGFloat shade) {
    [[NSColor colorWithCalibratedWhite:shade alpha:1] setFill];
    [[NSBezierPath bezierPathWithOvalInRect:r] fill];
}
static void bud(CGFloat x,CGFloat direction) {
    [NSGraphicsContext saveGraphicsState];
    NSAffineTransform *t=[NSAffineTransform transform]; [t translateXBy:x yBy:0];
    [t scaleXBy:direction yBy:1]; [t rotateByDegrees:10]; [t concat];
    [[NSColor whiteColor] setFill];
    [[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(-1.4,4.5,3,13) xRadius:1.35 yRadius:1.35] fill];
    oval(NSMakeRect(-2.1,14,8,8.6),1);
    oval(NSMakeRect(4.4,14.8,3.6,5.4),.93);
    oval(NSMakeRect(-.6,19.2,3.2,1.65),.18);
    oval(NSMakeRect(-.38,6,1,1),.22);
    [NSGraphicsContext restoreGraphicsState];
}
int main(void){ @autoreleasepool {
    for(int k=1;k<=2;k++){
        NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL pixelsWide:29*k pixelsHigh:29*k bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
        [NSGraphicsContext saveGraphicsState];
        [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithBitmapImageRep:rep]];
        NSAffineTransform *t=[NSAffineTransform transform];[t scaleBy:k];[t concat];
        NSBezierPath *tile=[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(.25,.25,28.5,28.5) xRadius:6 yRadius:6];
        [tile addClip];
        NSGradient *bg=[[NSGradient alloc] initWithStartingColor:[NSColor colorWithCalibratedRed:.035 green:.19 blue:.52 alpha:1] endingColor:[NSColor colorWithCalibratedRed:.24 green:.61 blue:.99 alpha:1]];
        [bg drawInBezierPath:tile angle:90];
        [[NSColor colorWithWhite:1 alpha:.18] setFill];
        [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(-15,14,59,28)] fill];
        [[NSColor colorWithWhite:0 alpha:.36] setStroke];[tile setLineWidth:1];[tile stroke];
        NSShadow *shadow=[NSShadow new]; [shadow setShadowColor:[NSColor colorWithWhite:0 alpha:.52]];
        [shadow setShadowBlurRadius:k*.8];[shadow setShadowOffset:NSMakeSize(0,-.6*k)]; [shadow set];
        bud(8.9,1);bud(20.1,-1);
        [NSGraphicsContext restoreGraphicsState];
        NSData *png=[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if(![png writeToFile:k==1?@"icon.png":@"icon@2x.png" atomically:YES]) return 1;
    }
    return 0;
}}
