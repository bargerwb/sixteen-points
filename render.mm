#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "stage.h"
#include <chrono>
struct Lens {
    V target;
    float width, angle, distance, t, focus, yaw, iris, anchorX, anchorY;
};
Lens stage(Mesh &, float);
int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc < 4) {
            fprintf(stderr, "render width first lastExclusive [stride]\n");
            return 2;
        }
        int w = atoi(argv[1]), h = w * 9 / 16, sh = w < 1000 ? 1536 : 3072;
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        id<MTLCommandQueue> q = [dev newCommandQueue];
        NSError *err = nil;
        NSString *src = [NSString stringWithContentsOfFile:@"sun.metal"
                                                  encoding:NSUTF8StringEncoding
                                                     error:&err];
        // Optional diagnostic pass added for the public breakdown.
        if (const char *mode = getenv("MESH_VIEW")) {
            NSString *flags = !strcmp(mode, "prism") ? @"#define MESH_VIEW 1\n#define PRISM 1\n"
                                                     : @"#define MESH_VIEW 1\n";
            src = [flags stringByAppendingString:src];
        }
        id<MTLLibrary> lib = [dev newLibraryWithSource:src options:nil error:&err];
        if (!lib) {
            NSLog(@"%@", err);
            return 1;
        }
        auto tex = [&](MTLPixelFormat fmt, int a, int b, bool out = false) {
            auto d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt
                                                                        width:a
                                                                       height:b
                                                                    mipmapped:NO];
            d.storageMode = out ? MTLStorageModeShared : MTLStorageModePrivate;
            d.usage = out ? MTLTextureUsageShaderWrite
                          : MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
            return [dev newTextureWithDescriptor:d];
        };
        const auto dep = MTLPixelFormatDepth32Float, col = MTLPixelFormatRGBA16Float;
        auto z = tex(dep, w, h), shadow = tex(dep, sh, sh), beauty = tex(col, w, h),
             aux = tex(col, w, h), out = tex(MTLPixelFormatRGBA8Unorm, w, h, true);
        auto pipeline = [&](bool light) {
            MTLRenderPipelineDescriptor *r = [MTLRenderPipelineDescriptor new];
            r.vertexFunction = [lib newFunctionWithName:light ? @"sun" : @"camera"];
            r.depthAttachmentPixelFormat = dep;
            if (!light) {
                r.fragmentFunction = [lib newFunctionWithName:@"shade"];
                r.colorAttachments[0].pixelFormat = col;
                r.colorAttachments[1].pixelFormat = col;
            }
            NSError *e = nil;
            auto p = [dev newRenderPipelineStateWithDescriptor:r error:&e];
            if (!p) {
                NSLog(@"%@", e);
                exit(1);
            }
            return p;
        };
        auto a = pipeline(true), b = pipeline(false);
        auto post = [dev newComputePipelineStateWithFunction:[lib newFunctionWithName:@"finish"]
                                                       error:&err];
        if (!post) {
            NSLog(@"%@", err);
            return 1;
        }
        MTLDepthStencilDescriptor *ds = [MTLDepthStencilDescriptor new];
        ds.depthCompareFunction = MTLCompareFunctionLess;
        ds.depthWriteEnabled = YES;
        auto depth = [dev newDepthStencilStateWithDescriptor:ds];
        std::vector<unsigned char> pixels(w * h * 4);
        std::vector<uint16_t> sums(pixels.size());
        Mesh m;
        m.v.reserve(2500000);
        id<MTLBuffer> data = nil;
        auto start = std::chrono::steady_clock::now();
        int count = 0;
        for (int i = atoi(argv[2]); i < atoi(argv[3]); i += argc > 4 ? atoi(argv[4]) : 1) {
            @autoreleasepool {
                // A narrow shutter keeps the contact readable. Accumulate subframes
                // only where the stroke, wrist, turn or jump covers significant distance.
                int samples = getenv("EXPOSE") && i > 0
                                  ? ((i < 218 || (i >= 366 && i <= 413)) ? 5 : (i < 584 ? 3 : 1))
                                  : 1;
                for (int pass = 0; pass < samples; ++pass) {
                    @autoreleasepool {
                        float phase = (pass + .5f) / samples - .5f;
                        m.v.clear();
                        Lens l = stage(m, (i + phase * (i < 218 ? .18f : .29f)) / 24.f);
                        size_t size = m.v.size() * sizeof(Vertex);
                        if (!data || data.length < size)
                            data = [dev newBufferWithLength:size * 1.3
                                                    options:MTLResourceStorageModeShared];
                        memcpy(data.contents, m.v.data(), size);
                        auto c = [q commandBuffer];
                        for (int j = 0; j < 2; j++) {
                            auto d = [MTLRenderPassDescriptor renderPassDescriptor];
                            d.depthAttachment.texture = j ? z : shadow;
                            d.depthAttachment.clearDepth = 1;
                            d.depthAttachment.loadAction = MTLLoadActionClear;
                            d.depthAttachment.storeAction =
                                j ? MTLStoreActionDontCare : MTLStoreActionStore;
                            if (j)
                                for (int k = 0; k < 2; k++) {
                                    auto o = d.colorAttachments[k];
                                    o.texture = k ? aux : beauty;
                                    o.loadAction = MTLLoadActionClear;
                                    o.storeAction = MTLStoreActionStore;
                                    o.clearColor = MTLClearColorMake(1, .91, .71, k ? 0 : 1000);
                                }
                            auto enc = [c renderCommandEncoderWithDescriptor:d];
                            [enc setRenderPipelineState:j ? b : a];
                            [enc setDepthStencilState:depth];
                            [enc setVertexBuffer:data offset:0 atIndex:0];
                            [enc setVertexBytes:&l length:sizeof(l) atIndex:1];
                            if (j) {
                                [enc setFragmentTexture:shadow atIndex:0];
                                [enc setFragmentBytes:&l length:sizeof(l) atIndex:1];
                            }
                            [enc drawPrimitives:MTLPrimitiveTypeTriangle
                                    vertexStart:0
                                    vertexCount:m.v.size()];
                            [enc endEncoding];
                        }
                        auto e = [c computeCommandEncoder];
                        [e setComputePipelineState:post];
                        [e setTexture:beauty atIndex:0];
                        [e setTexture:aux atIndex:1];
                        [e setTexture:out atIndex:2];
                        [e setBytes:&l length:sizeof(l) atIndex:0];
                        [e dispatchThreads:MTLSizeMake(w, h, 1)
                            threadsPerThreadgroup:MTLSizeMake(16, 8, 1)];
                        [e endEncoding];
                        [c commit];
                        [c waitUntilCompleted];
                        if (c.error) {
                            NSLog(@"%@", c.error);
                            return 1;
                        }
                        [out getBytes:pixels.data()
                            bytesPerRow:w * 4
                             fromRegion:MTLRegionMake2D(0, 0, w, h)
                            mipmapLevel:0];
                        if (samples > 1) {
                            const int n = int(pixels.size());
                            if (!pass)
                                for (int j = 0; j < n; j++)
                                    sums[j] = pixels[j];
                            else if (pass + 1 == samples) {
                                if (samples == 5)
                                    for (int j = 0; j < n; j++)
                                        pixels[j] = (sums[j] + pixels[j] + 2) / 5;
                                else
                                    for (int j = 0; j < n; j++)
                                        pixels[j] = (sums[j] + pixels[j] + 1) / 3;
                            } else
                                for (int j = 0; j < n; j++)
                                    sums[j] += pixels[j];
                        }
                    }
                }
                if (fwrite(pixels.data(), 1, pixels.size(), stdout) != pixels.size())
                    return 1;
                if (++count == 1 || count % 48 == 0)
                    fprintf(stderr, "%d: %zu tri, %.1f fps\n", i, m.v.size() / 3,
                            count / std::chrono::duration<double>(std::chrono::steady_clock::now() -
                                                                  start)
                                        .count());
            }
        }
        return 0;
    }
}
