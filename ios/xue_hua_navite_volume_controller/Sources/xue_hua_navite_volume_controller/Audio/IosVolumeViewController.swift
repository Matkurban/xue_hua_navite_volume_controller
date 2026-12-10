import MediaPlayer
import UIKit

internal final class IosVolumeViewController {
    private var volumeView: MPVolumeView?
    private weak var volumeSlider: UISlider?

    func ensureConfigured(showHUD: Bool) {
        let work: () -> Void = { [weak self] in
            self?.configureOnMainThread(showHUD: showHUD)
        }
        if Thread.isMainThread {
            work()
        } else {
            DispatchQueue.main.async(execute: work)
        }
    }

    func applySliderVolume(
        _ value: Double,
        showHUD: Bool,
        globalShowHUD: Bool
    ) {
        let clamped = VolumeClampHelper.clamp(value)
        let work: () -> Void = { [weak self] in
            guard let self = self else { return }
            self.configureOnMainThread(showHUD: showHUD)
            self.resolveSliderIfNeeded()
            self.volumeSlider?.setValue(Float(clamped), animated: false)
            self.volumeSlider?.sendActions(for: .touchUpInside)

            if showHUD != globalShowHUD {
                DispatchQueue.main.async { [weak self] in
                    self?.configureOnMainThread(showHUD: globalShowHUD)
                }
            }
        }
        if Thread.isMainThread {
            work()
        } else {
            DispatchQueue.main.async(execute: work)
        }
    }

    func removeVolumeView() {
        let work: () -> Void = { [weak self] in
            self?.volumeView?.removeFromSuperview()
            self?.volumeView = nil
            self?.volumeSlider = nil
        }
        if Thread.isMainThread {
            work()
        } else {
            DispatchQueue.main.async(execute: work)
        }
    }

    private func configureOnMainThread(showHUD: Bool) {
        if volumeView == nil {
            let view = MPVolumeView(frame: CGRect(x: -2000, y: -2000, width: 1, height: 1))
            view.clipsToBounds = true
            volumeView = view
            resolveSliderIfNeeded()
        }

        guard let view = volumeView else { return }
        if showHUD {
            view.removeFromSuperview()
        } else {
            view.alpha = 0.01
            view.isHidden = false
            if view.superview == nil, let window = activeKeyWindow() {
                window.addSubview(view)
            }
        }
    }

    private func resolveSliderIfNeeded() {
        guard volumeSlider == nil, let view = volumeView else { return }
        for subview in view.subviews {
            if let slider = subview as? UISlider {
                volumeSlider = slider
                break
            }
        }
    }

    private func activeKeyWindow() -> UIWindow? {
        for scene in UIApplication.shared.connectedScenes {
            if let windowScene = scene as? UIWindowScene {
                for window in windowScene.windows where window.isKeyWindow {
                    return window
                }
                if let first = windowScene.windows.first {
                    return first
                }
            }
        }
        return nil
    }
}
