#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Read the single work queue in RETOMADA.md. Never run a task or change Git."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import subprocess
from typing import NamedTuple

ROOT = Path(__file__).resolve().parents[1]
BRANCH = "feature/mdma-revisao-2"
RC_BRANCH = "feature/mdma-1.0-rc"
REMOTE = "https://github.com/mdmarinato/MDMA.git"
START, END = "<!-- fila-inicio -->", "<!-- fila-fim -->"
STATES = {"ABERTO", "EM_CURSO", "FALHOU", "BLOQUEADO", "ADIADO", "PASSOU"}
ENVIRONMENTS = ("HOST", "EMU", "FM1", "REVISAO")


class Task(NamedTuple):
    key: str
    environment: str
    state: str
    requires: str
    skill: str
    goal: str
    record: str

    @property
    def parents(self):
        return [] if self.requires == "-" else self.requires.split(",")


def parse_queue(text):
    if text.count(START) != 1 or text.count(END) != 1:
        raise ValueError("Marcadores da fila ausentes ou repetidos")
    lines = text.split(START)[1].split(END)[0].strip().splitlines()
    if END not in text.split(START)[1] or len(lines) < 3:
        raise ValueError("Fila vazia ou incompleta")
    tasks = {}
    for line in lines[2:]:
        fields = [s.strip() for s in line.strip("|").split("|")]
        if len(fields) != 7 or not all(fields):
            raise ValueError(f"Esperadas sete colunas preenchidas em {line}")
        t = Task(*fields)
        if not re.fullmatch(r"[A-Z0-9-]+", t.key) or t.key in tasks:
            raise ValueError(f"ID inválido ou repetido em {line}")
        if t.environment not in ENVIRONMENTS or t.state not in STATES:
            raise ValueError(f"{t.key} · ambiente ou estado inválido")
        if not re.fullmatch(r"fm1-[a-z0-9-]+", t.skill):
            raise ValueError(f"{t.key} · skill inválida")
        for parent in t.parents:
            if parent not in tasks:
                raise ValueError(f"{t.key} · declare {parent} antes da tarefa dependente")
            if t.state in {"PASSOU", "EM_CURSO"} and tasks[parent].state != "PASSOU":
                raise ValueError(f"{t.key} · pré-requisito pendente {parent}")
        if t.state != "ABERTO" and t.record == "-":
            raise ValueError(f"{t.key} · falta o registro da decisão")
        tasks[t.key] = t
    return tasks


def validate_files(tasks, root, digest):
    for t in tasks.values():
        skill = root / ".agents/skills" / t.skill / "SKILL.md"
        if not skill.is_file() or f"name: {t.skill}" not in skill.read_text().splitlines():
            raise ValueError(f"{t.key} · confira {skill}")
        if t.record == "-":
            continue
        record = (root / t.record).resolve()
        if not record.is_relative_to(root) or not record.is_file() or record.suffix != ".md":
            raise ValueError(f"{t.key} · registro Markdown não encontrado no repositório")
        report = record.read_text()
        if t.key not in report or (t.state == "PASSOU" and digest not in report):
            raise ValueError(f"{t.key} · confira ID e hash da imagem no relatório ou reabra a tarefa")


def eligible(tasks):
    return [t for t in tasks.values() if t.state in {"ABERTO", "EM_CURSO", "FALHOU"}
            and all(tasks[p].state == "PASSOU" for p in t.parents)]


def git(*args):
    return subprocess.check_output(
        ["git", *args], cwd=ROOT, text=True, timeout=25,
        env=dict(os.environ, GIT_TERMINAL_PROMPT="0")).strip()


def new_round(t, head, digest, image):
    folder = ROOT / "build/rodadas"
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"{t.key}-{head[:10]}.md"
    with path.open("x") as out:
        out.write(f"""# {t.key} · {t.environment}

Base Git {head} · conferir diff local antes de atribuir resultados
Manifesto de partida {digest} · {image}
Skill .agents/skills/{t.skill}/SKILL.md · registro anterior {t.record}

## Critério
{t.goal}

## Prova
- Responsável, ambiente, versões, opções, equipamento e estado inicial
- Imagem medida, SHA-256 real e revisão do código
- Hipótese e resultado que a refutaria
- Pré-condição, gestos com duração ou comando, esperado, observado e frequência

| Ensaio | Ambiente | Resultado | Evidência reproduzível | Lacuna |
| --- | --- | --- | --- | --- |
| {t.key} | {t.environment} | NAO_TESTADO | | |

## Correção e contraprova
- ID, prioridade, consequência musical, descoberta espontânea ou via GLO
- Falha na base, causa, mudança mínima, teste de regressão e recuo
- Hash novo, A/B, vizinhos, recursos e revisão independente em outra rota

## Decisão
- O que passou, o que falhou e o que continua bloqueado
- Commit de implementação, PR, IDs reabertos e próximo gesto ou comando
""")
    return path.relative_to(ROOT)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--remote", action="store_true", help="comparar HEAD com a branch no GitHub")
    parser.add_argument("--rodada", metavar="ID", help="abrir ficha local sem sobrescrever")
    args = parser.parse_args()
    tasks = parse_queue((ROOT / "RETOMADA.md").read_text())
    active = next(ROOT / f"firmware/{kind}.sha256"
                  for kind in ("development", "preview", "candidate", "release")
                  if (ROOT / f"firmware/{kind}.sha256").is_file())
    digest, image = active.read_text().split()
    validate_files(tasks, ROOT, digest)
    head = git("rev-parse", "HEAD") if (ROOT / ".git").exists() else "sem-git"
    branch = git("branch", "--show-current") if head != "sem-git" else ""
    target = branch if branch in (BRANCH, RC_BRANCH) else "main"
    context = "RC de integração (origem: PR #41)" if target == RC_BRANCH else ("PR #41" if target == BRANCH else "main")
    print(f"{branch or 'sem branch'} · {head} · {context} · RETOMADA.md")
    if args.remote:
        result = git("ls-remote", "--exit-code", REMOTE, f"refs/heads/{target}")
        upstream = result.split()[0]
        if head != upstream or branch != target:
            raise ValueError(f"Divergência com {target} em {upstream}. Confira Git e PR antes de editar.")
        print("HEAD coincide com a ponta pública da branch. Confira também o diff e o PR.")
    for name in ("release", "candidate", "preview", "development"):
        manifest = ROOT / f"firmware/{name}.sha256"
        if manifest.is_file():
            print(name, manifest.read_text().strip())
    binary = ROOT / "build" / image
    if binary.is_file():
        actual = hashlib.sha256(binary.read_bytes()).hexdigest()
        print("Binário local confere com o manifesto." if actual == digest
              else f"ATENÇÃO · binário local divergente {actual}")
    else:
        print("Imagem local ausente. O manifesto identifica a referência.")
    choices = eligible(tasks)
    if args.rodada:
        task = tasks.get(args.rodada)
        if task not in choices:
            raise ValueError("ID inexistente, pendente de pré-requisito ou fora da fila ativa")
        print("Ficha local", new_round(task, head, digest, image))
        return
    for env in ENVIRONMENTS:
        first = next((t for t in choices if t.environment == env), None)
        if first:
            print(f"{env} · {first.key} · {first.skill} · {first.goal}")
    for state in ("FALHOU", "EM_CURSO", "BLOQUEADO", "ADIADO"):
        keys = [t.key for t in tasks.values() if t.state == state]
        if keys:
            print(state, *keys)
    if not choices:
        print("Sem tarefas elegíveis. Verifique bloqueios e decisão de revisão.")
    print("Leia .agents/skills/fm1-cycle/SKILL.md. Ficha local com python3 tools/retomar.py --rodada ID")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        raise SystemExit(str(error)) from error
