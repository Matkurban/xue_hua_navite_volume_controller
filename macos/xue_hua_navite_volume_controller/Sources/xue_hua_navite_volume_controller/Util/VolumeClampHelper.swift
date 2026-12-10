import Foundation

internal enum VolumeClampHelper {
    static func clamp(_ value: Double, min lower: Double = 0.0, max upper: Double = 1.0) -> Double {
        return Swift.min(Swift.max(value, lower), upper)
    }
}
