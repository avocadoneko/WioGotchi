import Foundation
import AVFoundation
import CoreGraphics
import ImageIO
import CoreVideo

// Encode numbered PNG review frames using the macOS video encoder.
let args = CommandLine.arguments
guard args.count == 8, let width = Int(args[3]), let height = Int(args[4]),
      let fps = Int32(args[5]), let count = Int(args[6]), let offset = Int(args[7]) else {
    fatalError("Usage: encode-preview input-directory output.mp4 width height fps frames first-index")
}
let directory = URL(fileURLWithPath: args[1], isDirectory: true)
let output = URL(fileURLWithPath: args[2])
if FileManager.default.fileExists(atPath: output.path) { try FileManager.default.removeItem(at: output) }
let writer = try AVAssetWriter(outputURL: output, fileType: .mp4)
writer.shouldOptimizeForNetworkUse = true
let settings: [String: Any] = [
    AVVideoCodecKey: AVVideoCodecType.h264,
    AVVideoWidthKey: width, AVVideoHeightKey: height,
    AVVideoCompressionPropertiesKey: [
        AVVideoAverageBitRateKey: max(400_000, width * height * 3),
        AVVideoMaxKeyFrameIntervalKey: fps * 2,
        AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel
    ]
]
let input = AVAssetWriterInput(mediaType: .video, outputSettings: settings)
input.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: input, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA,
    kCVPixelBufferWidthKey as String: width,
    kCVPixelBufferHeightKey as String: height,
    kCVPixelBufferCGImageCompatibilityKey as String: true,
    kCVPixelBufferCGBitmapContextCompatibilityKey as String: true
])
guard writer.canAdd(input) else { fatalError("Cannot add video input") }
writer.add(input)
guard writer.startWriting() else { fatalError("Cannot start video: \(String(describing: writer.error))") }
writer.startSession(atSourceTime: .zero)
for index in 0..<count {
    while !input.isReadyForMoreMediaData {
        if writer.status == .failed { fatalError("Video failed: \(String(describing: writer.error))") }
        Thread.sleep(forTimeInterval: 0.002)
    }
    autoreleasepool {
        let url = directory.appendingPathComponent(String(format: "%03d.png", index + offset))
        guard let source = CGImageSourceCreateWithURL(url as CFURL, nil),
              let image = CGImageSourceCreateImageAtIndex(source, 0, nil),
              let pool = adaptor.pixelBufferPool else { fatalError("Cannot load frame \(url.path)") }
        var buffer: CVPixelBuffer?
        guard CVPixelBufferPoolCreatePixelBuffer(kCFAllocatorDefault, pool, &buffer) == kCVReturnSuccess,
              let pixelBuffer = buffer else { fatalError("Cannot allocate frame") }
        CVPixelBufferLockBaseAddress(pixelBuffer, [])
        defer { CVPixelBufferUnlockBaseAddress(pixelBuffer, []) }
        guard let context = CGContext(data: CVPixelBufferGetBaseAddress(pixelBuffer), width: width, height: height,
            bitsPerComponent: 8, bytesPerRow: CVPixelBufferGetBytesPerRow(pixelBuffer),
            space: CGColorSpaceCreateDeviceRGB(),
            bitmapInfo: CGBitmapInfo.byteOrder32Little.rawValue | CGImageAlphaInfo.premultipliedFirst.rawValue) else {
            fatalError("Cannot draw frame")
        }
        context.interpolationQuality = .none
        context.draw(image, in: CGRect(x: 0, y: 0, width: width, height: height))
        guard adaptor.append(pixelBuffer, withPresentationTime: CMTime(value: Int64(index), timescale: fps)) else {
            fatalError("Cannot append frame: \(String(describing: writer.error))")
        }
    }
}
input.markAsFinished()
let done = DispatchSemaphore(value: 0)
writer.finishWriting { done.signal() }
guard done.wait(timeout: .now() + 60) == .success, writer.status == .completed else {
    fatalError("Cannot finish video: \(String(describing: writer.error))")
}
print("Encoded \(output.lastPathComponent)")
