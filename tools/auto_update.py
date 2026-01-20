#!/usr/bin/env python3
"""
Blue Protocol Auto Updater
게임 업데이트 후 Il2CppDumper 실행 및 offsets.h 자동 업데이트
"""

import subprocess
import hashlib
import json
import re
import sys
import shutil
from pathlib import Path
from datetime import datetime


class AutoUpdater:
    def __init__(self):
        # dll/tools/auto_update.py 기준
        self.dll_dir = Path(__file__).parent.parent  # dll/
        self.base_dir = self.dll_dir.parent          # blueprotocol/
        self.tools_dir = self.dll_dir / "tools"      # dll/tools/
        self.build_dir = self.dll_dir / "build"      # dll/build/

        # 설정 파일 로드
        self.paths = self._load_json(self.base_dir / "paths.json")
        self.mappings = self._load_json(self.tools_dir / "offset_mapping.json")

        # Il2CppDumper 경로 (blueprotocol/tools/Il2CppDumper)
        self.dumper_dir = self.base_dir / "tools" / "Il2CppDumper"
        self.dumper_exe = self.dumper_dir / "Il2CppDumper.exe"
        self.dump_cs = self.dumper_dir / "dump.cs"

        # offsets.h 경로
        self.offsets_h = self.dll_dir / "src" / "offsets.h"

        # 해시 파일 (변경 감지용)
        self.hash_file = self.tools_dir / ".game_hash"

    def _load_json(self, path: Path) -> dict:
        with open(path, 'r', encoding='utf-8') as f:
            return json.load(f)

    def _get_file_hash(self, path: str) -> str:
        """파일의 MD5 해시 계산"""
        hash_md5 = hashlib.md5()
        with open(path, 'rb') as f:
            for chunk in iter(lambda: f.read(8192), b''):
                hash_md5.update(chunk)
        return hash_md5.hexdigest()

    def _check_game_updated(self) -> tuple[bool, str]:
        """GameAssembly.dll 변경 여부 확인"""
        game_dll = self.paths["game_assembly"]
        current_hash = self._get_file_hash(game_dll)

        if self.hash_file.exists():
            saved_hash = self.hash_file.read_text().strip()
            if saved_hash == current_hash:
                return False, current_hash

        return True, current_hash

    def _save_hash(self, hash_value: str):
        """해시 저장"""
        self.hash_file.write_text(hash_value)

    def run_dumper(self) -> bool:
        """Il2CppDumper 실행"""
        game_dll = self.paths["game_assembly"]
        metadata = self.paths["global_metadata"]

        print(f"[*] Il2CppDumper 실행 중...")
        print(f"    GameAssembly: {game_dll}")
        print(f"    Metadata: {metadata}")

        try:
            result = subprocess.run(
                [str(self.dumper_exe), game_dll, metadata],
                cwd=str(self.dumper_dir),
                capture_output=True,
                text=True,
                timeout=300
            )

            # Il2CppDumper는 키 입력 대기로 에러 코드 반환할 수 있음
            # "Done!" 메시지가 있으면 성공으로 간주
            if "Done!" in result.stdout or "Done!" in result.stderr:
                print("[+] 덤프 완료!")
                return True
            else:
                print(f"[-] 덤프 실패:")
                print(result.stdout)
                print(result.stderr)
                return False

        except subprocess.TimeoutExpired:
            print("[-] 덤프 타임아웃 (5분 초과)")
            return False
        except Exception as e:
            print(f"[-] 덤프 에러: {e}")
            return False

    def parse_dump_cs(self) -> dict:
        """dump.cs 파싱하여 오프셋 추출 (클래스 컨텍스트 추적)"""
        print(f"[*] dump.cs 파싱 중...")

        offsets = {}

        with open(self.dump_cs, 'r', encoding='utf-8') as f:
            lines = f.readlines()

        total_lines = len(lines)
        print(f"    총 {total_lines:,} 줄 처리 중...")

        current_class = None
        last_rva = None
        last_rva_line = -1

        for i, line in enumerate(lines):
            # 클래스 선언 추적: public class ClassName : BaseClass // TypeDefIndex
            class_match = re.search(r'(?:public|internal|private)?\s*(?:sealed\s+)?(?:abstract\s+)?class\s+(\w+)', line)
            if class_match:
                current_class = class_match.group(1)
                continue

            # RVA 라인 검색: // RVA: 0xHHHHHH
            rva_match = re.search(r'RVA:\s*(0x[0-9A-Fa-f]+)', line)
            if rva_match:
                last_rva = rva_match.group(1)
                last_rva_line = i
                continue

            # 메서드 시그니처 라인 (RVA 다음 줄)
            if last_rva and i == last_rva_line + 1 and current_class:
                for name, mapping in self.mappings.items():
                    if name in offsets:
                        continue

                    target_class = mapping.get("class", "")
                    signature = mapping.get("signature", "")

                    # 클래스와 시그니처 모두 매칭 확인
                    if current_class == target_class and signature in line:
                        offsets[name] = last_rva
                        break

        found = len(offsets)
        total = len(self.mappings)
        print(f"[+] {found}/{total}개 오프셋 찾음")

        # 찾지 못한 오프셋 경고
        missing = set(self.mappings.keys()) - set(offsets.keys())
        if missing:
            print(f"[!] 찾지 못한 오프셋:")
            for name in missing:
                target = self.mappings[name]
                print(f"    - {name} (class: {target.get('class', '?')})")

        return offsets

    def update_offsets_h(self, new_offsets: dict) -> list:
        """offsets.h 업데이트"""
        print(f"[*] offsets.h 업데이트 중...")

        with open(self.offsets_h, 'r', encoding='utf-8') as f:
            content = f.read()

        changes = []

        for name, new_rva in new_offsets.items():
            # constexpr uintptr_t Name = 0x...;
            pattern = rf'(constexpr\s+uintptr_t\s+{name}\s*=\s*)(0x[0-9A-Fa-f]+)'
            match = re.search(pattern, content)

            if match:
                old_rva = match.group(2)
                # 대소문자 무시하고 비교
                if old_rva.upper() != new_rva.upper():
                    content = re.sub(pattern, rf'\g<1>{new_rva}', content)
                    changes.append((name, old_rva, new_rva))
            else:
                print(f"[!] offsets.h에서 {name} 찾지 못함")

        if changes:
            # 백업 생성
            backup_path = str(self.offsets_h) + '.bak'
            shutil.copy2(self.offsets_h, backup_path)
            print(f"[+] 백업 생성: {backup_path}")

            # 저장
            with open(self.offsets_h, 'w', encoding='utf-8') as f:
                f.write(content)

        return changes

    def build_dll(self) -> bool:
        """DLL 빌드 (cmake --build)"""
        print(f"[*] DLL 빌드 중...")

        if not self.build_dir.exists():
            print(f"[-] 빌드 디렉토리 없음: {self.build_dir}")
            print("    먼저 cmake로 프로젝트를 구성하세요.")
            return False

        try:
            result = subprocess.run(
                ["cmake", "--build", ".", "--config", "Release", "--target", "StarASIA"],
                cwd=str(self.build_dir),
                capture_output=True,
                timeout=300
            )

            # 바이트를 문자열로 디코딩 (인코딩 에러 무시)
            stdout = result.stdout.decode('utf-8', errors='replace')
            stderr = result.stderr.decode('utf-8', errors='replace')

            if result.returncode == 0:
                print("[+] 빌드 성공!")
                # 빌드된 DLL 경로 출력
                dll_path = self.build_dir / "bin" / "Release" / "StarASIA.dll"
                if dll_path.exists():
                    print(f"    DLL: {dll_path}")
                return True
            else:
                print(f"[-] 빌드 실패 (코드: {result.returncode})")
                if stdout:
                    print("STDOUT:")
                    print(stdout[-2000:] if len(stdout) > 2000 else stdout)
                if stderr:
                    print("STDERR:")
                    print(stderr[-2000:] if len(stderr) > 2000 else stderr)
                return False

        except FileNotFoundError:
            print("[-] cmake를 찾을 수 없음. PATH에 cmake가 있는지 확인하세요.")
            return False
        except subprocess.TimeoutExpired:
            print("[-] 빌드 타임아웃 (5분 초과)")
            return False
        except Exception as e:
            print(f"[-] 빌드 에러: {e}")
            return False

    def run(self, force: bool = False, skip_dump: bool = False, skip_build: bool = False):
        """메인 실행"""
        print("=" * 50)
        print("  Blue Protocol Auto Updater")
        print("=" * 50)
        print()

        # 게임 업데이트 확인
        updated, current_hash = self._check_game_updated()

        if not updated and not force:
            print("[*] GameAssembly.dll 변경 없음")
            print("    --force 옵션으로 강제 실행 가능")
            return

        if updated:
            print(f"[+] GameAssembly.dll 변경 감지됨!")
            print(f"    새 해시: {current_hash[:16]}...")
        else:
            print("[*] 강제 실행 모드")

        print()

        # Il2CppDumper 실행
        if not skip_dump:
            if not self.run_dumper():
                print("[-] 덤프 실패로 중단")
                return
        else:
            print("[*] 덤프 스킵 (기존 dump.cs 사용)")

        print()

        # dump.cs 파싱
        new_offsets = self.parse_dump_cs()

        if not new_offsets:
            print("[-] 오프셋을 찾지 못함")
            return

        print()

        # offsets.h 업데이트
        changes = self.update_offsets_h(new_offsets)

        print()

        # 결과 출력
        if changes:
            print("[+] 오프셋 변경사항:")
            for name, old_rva, new_rva in changes:
                print(f"    {name}: {old_rva} -> {new_rva}")
            print()
            print(f"[+] 총 {len(changes)}개 오프셋 업데이트됨")
        else:
            print("[*] 변경된 오프셋 없음")

        # 해시 저장
        self._save_hash(current_hash)

        print()

        # DLL 빌드
        if not skip_build:
            print()
            build_success = self.build_dll()
            print()

            if build_success:
                print("[+] 완료! DLL이 빌드되었습니다.")
                print()
                print("다음 단계:")
                print("  1. 게임에서 테스트")
            else:
                print("[!] 오프셋 업데이트 완료, 빌드 실패")
                print()
                print("다음 단계:")
                print("  1. 빌드 에러 수정")
                print("  2. 수동으로 DLL 재빌드")
                print("  3. 게임에서 테스트")
        else:
            print("[*] 빌드 스킵")
            print()
            print("[+] 완료!")
            print()
            print("다음 단계:")
            print("  1. dll/build 에서 DLL 재빌드")
            print("  2. 게임에서 테스트")


def main():
    import argparse

    parser = argparse.ArgumentParser(description='Blue Protocol Auto Updater')
    parser.add_argument('--force', '-f', action='store_true',
                        help='변경 여부와 관계없이 강제 실행')
    parser.add_argument('--skip-dump', '-s', action='store_true',
                        help='Il2CppDumper 실행 건너뛰기 (기존 dump.cs 사용)')
    parser.add_argument('--no-build', '-n', action='store_true',
                        help='DLL 빌드 건너뛰기')

    args = parser.parse_args()

    try:
        updater = AutoUpdater()
        updater.run(force=args.force, skip_dump=args.skip_dump, skip_build=args.no_build)
    except FileNotFoundError as e:
        print(f"[-] 파일 없음: {e}")
        sys.exit(1)
    except Exception as e:
        print(f"[-] 에러: {e}")
        sys.exit(1)


if __name__ == '__main__':
    main()
