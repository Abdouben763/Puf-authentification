from src.zkp_simulation import ZKPParameters, MCU, HOST

"""
Test du protocole ZKP

"""


def test_valid_authentification():
    params = ZKPParameters()
    mcu = MCU(params, name="STM32")
    host = HOST(params)

    host.register_mcu(mcu.name, mcu.get_public_key())

    commit, response = mcu.generate_proof()

    assert host.verify_proof(mcu.name, commit, response) is True


def test_invalid_response():
    params = ZKPParameters()
    mcu = MCU(params, name="STM32")
    host = HOST(params)

    host.register_mcu(mcu.name, mcu.get_public_key())

    commit, response = mcu.generate_proof()

    false_response = (response + 1) % params.q

    assert host.verify_proof(mcu.name, commit, false_response) is False


def test_invaled_commit():
    params = ZKPParameters()
    mcu = MCU(params, name="STM32")
    host = HOST(params)

    host.register_mcu(mcu.name, mcu.get_public_key())

    commit, response = mcu.generate_proof()

    false_commit = (commit + 1) % params.p

    assert host.verify_proof(mcu.name, false_commit, response) is False


def test_invalid_public_key():
    params = ZKPParameters()
    mcu = MCU(params, name="STM32")
    host = HOST(params)

    host.register_mcu(mcu.name, (mcu.get_public_key() + 1) % params.p)

    commit, response = mcu.generate_proof()

    assert host.verify_proof(mcu.name, commit, response) is False


def test_proof_changes():
    params = ZKPParameters()
    mcu = MCU(params, name="STM32")

    proof1 = mcu.generate_proof()
    proof2 = mcu.generate_proof()

    assert proof1 != proof2


def test_replay_attack():
    params = ZKPParameters()
    mcu = MCU(params, name="STM32")
    host = HOST(params)

    host.register_mcu(mcu.name, mcu.get_public_key())
    commit, response = mcu.generate_proof()

    assert host.verify_proof(mcu.name, commit, response) is True
    assert host.verify_proof(mcu.name, commit, response) is False
